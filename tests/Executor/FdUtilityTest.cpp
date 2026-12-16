#include "FdUtility.h"

#include <cerrno>
#include <gtest/gtest.h>
#include <poll.h>
#include <string>
#include <sys/resource.h>
#include <sys/stat.h>
#include <system_error>

namespace {

void ExpectByte(int fd, char expected) {
    pollfd event{fd, POLLIN, 0};
    ASSERT_EQ(poll(&event, 1, 100), 1);
    char byte{};
    ASSERT_EQ(read(fd, &byte, 1), 1);
    EXPECT_EQ(byte, expected);
}

TEST(UniqueFdTest, MoveClosesOldDescriptor) {
    auto a = OpenFile("/dev/null", O_RDONLY);
    auto b = OpenFile("/dev/null", O_RDONLY);
    int old = b.Get();
    int source = a.Get();

    UniqueFd moved(std::move(a));
    b = std::move(moved);
    EXPECT_FALSE(a);
    EXPECT_FALSE(moved);
    EXPECT_EQ(b.Get(), source);
    EXPECT_EQ(fcntl(old, F_GETFD), -1);
    EXPECT_EQ(errno, EBADF);
}

TEST(UniqueFdTest, ReleaseTransfersOwnership) {
    UniqueFd owner;
    {
        auto fd = OpenFile("/dev/null", O_RDONLY);
        owner.Reset(fd.Release());
        EXPECT_FALSE(fd);
    }
    EXPECT_NE(fcntl(owner.Get(), F_GETFD), -1);
}

TEST(UniqueFdTest, ResetToSameDescriptorKeepsItOpen) {
    auto fd = OpenFile("/dev/null", O_RDONLY);
    fd.Reset(fd.Get());
    EXPECT_NE(fcntl(fd.Get(), F_GETFD), -1);
}

TEST(PipeTest, TransfersDataAndSignalsEof) {
    auto pipe = Pipe::CreatePipe();
    ASSERT_EQ(write(pipe.out_.Get(), "x", 1), 1);
    ExpectByte(pipe.in_.Get(), 'x');
    pipe.out_.Reset();
    ASSERT_NE(fcntl(pipe.in_.Get(), F_SETFL, O_NONBLOCK), -1);
    char byte;
    EXPECT_EQ(read(pipe.in_.Get(), &byte, 1), 0);
}

TEST(PipeTest, BothEndsCloseOnExec) {
    auto pipe = Pipe::CreatePipe();
    EXPECT_EQ(fcntl(pipe.in_.Get(), F_GETFD), FD_CLOEXEC);
    EXPECT_EQ(fcntl(pipe.out_.Get(), F_GETFD), FD_CLOEXEC);
}

TEST(ScopeRedirectTest, RestoresNestedTargetsAndFlags) {
    auto a = Pipe::CreatePipe();
    auto b = Pipe::CreatePipe();
    auto c = Pipe::CreatePipe();
    const int target = a.out_.Get();
    ASSERT_NE(fcntl(target, F_SETFD, FD_CLOEXEC), -1);
    {
        ScopeRedirect outer(target, b.out_.Get());
        {
            ScopeRedirect inner(target, c.out_.Get());
            ASSERT_EQ(write(target, "c", 1), 1);
        }
        ASSERT_EQ(write(target, "b", 1), 1);
    }
    ASSERT_EQ(write(target, "a", 1), 1);
    ExpectByte(a.in_.Get(), 'a');
    ExpectByte(b.in_.Get(), 'b');
    ExpectByte(c.in_.Get(), 'c');
    EXPECT_EQ(fcntl(target, F_GETFD), FD_CLOEXEC);
}

TEST(ScopeRedirectTest, BadSourceLeavesTargetUsable) {
    auto pipe = Pipe::CreatePipe();
    EXPECT_THROW(ScopeRedirect(pipe.out_.Get(), -1), std::system_error);
    ASSERT_EQ(write(pipe.out_.Get(), "a", 1), 1);
    ExpectByte(pipe.in_.Get(), 'a');
}

TEST(FdManagerTest, ExecutesInOrder) {
    auto pipe = Pipe::CreatePipe();
    auto target = OpenFile("/dev/null", O_WRONLY);
    FdManager mgr;
    mgr.AddAction(Dup(pipe.out_.Get(), target.Get()));
    mgr.AddAction(Close(pipe.out_.Get()));
    int source = pipe.out_.Release();
    ASSERT_TRUE(mgr.Apply());
    EXPECT_EQ(fcntl(source, F_GETFD), -1);
    ASSERT_EQ(write(target.Get(), "x", 1), 1);
    ExpectByte(pipe.in_.Get(), 'x');
}

TEST(FdManagerTest, StopsOnFirstError) {
    auto fd = OpenFile("/dev/null", O_RDONLY);
    FdManager mgr;
    mgr.AddAction(Dup(-1, fd.Get()));
    mgr.AddAction(Close(fd.Get()));
    EXPECT_FALSE(mgr.Apply());
    EXPECT_EQ(errno, EBADF);
    EXPECT_NE(fcntl(fd.Get(), F_GETFD), -1);
}

TEST(OpenFileTest, RespectsCreationMode) {
    char dir[] = "/tmp/fdutility-XXXXXX";
    ASSERT_NE(mkdtemp(dir), nullptr);
    const auto path = std::string(dir) + "/file";
    auto fd = OpenFile(path.c_str(), O_CREAT | O_EXCL | O_WRONLY, 0400);
    EXPECT_EQ(unlink(path.c_str()), 0);
    EXPECT_EQ(rmdir(dir), 0);
    struct stat info{};
    ASSERT_EQ(fstat(fd.Get(), &info), 0);
    EXPECT_EQ(info.st_mode & 0777, 0400);
}

TEST(OpenFileTest, MissingPathThrows) {
    EXPECT_THROW(OpenFile("/dev/null/missing", O_RDONLY), std::system_error);
}

// Only called in a test child. Existing descriptors remain usable.
void LimitDescriptors() {
    struct rlimit limit{};
    if (getrlimit(RLIMIT_NOFILE, &limit) == -1) {
        _exit(2);
    }
    limit.rlim_cur = 0;
    if (setrlimit(RLIMIT_NOFILE, &limit) == -1) {
        _exit(2);
    }
}

TEST(PipeTest, ThrowsWhenNoDescriptorsAreAvailable) {
    ASSERT_EXIT(
        {
            LimitDescriptors();
            try {
                auto pipe = Pipe::CreatePipe();
                _exit(1);
            } catch (const std::system_error& error) {
                _exit(error.code().value() == EMFILE ? 0 : 1);
            }
        },
        ::testing::ExitedWithCode(0), "");
}

TEST(ScopeRedirectTest, FailedSaveDoesNotRedirectTarget) {
    auto pipe = Pipe::CreatePipe();
    auto source = OpenFile("/dev/null", O_RDONLY);
    ASSERT_EXIT(
        {
            LimitDescriptors();
            try {
                ScopeRedirect redirect(pipe.out_.Get(), source.Get());
                _exit(1);
            } catch (const std::system_error&) {
                _exit(write(pipe.out_.Get(), "x", 1) == 1 ? 0 : 1);
            }
        },
        ::testing::ExitedWithCode(0), "");
}

}  // namespace
