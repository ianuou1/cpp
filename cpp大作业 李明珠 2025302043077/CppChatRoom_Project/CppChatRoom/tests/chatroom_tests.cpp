#include "chat/common.hpp"
#include "chat/protocol.hpp"
#include "chat/storage.hpp"
#include "chat/util.hpp"

#include <filesystem>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// Lightweight test harness: no third-party dependency is required.
namespace {
struct TestCase {
    std::string name;
    std::function<void()> body;
};

int passed = 0;
int failed = 0;

void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void requireEqual(const std::string& actual,
                  const std::string& expected,
                  const std::string& message) {
    if (actual != expected) {
        throw std::runtime_error(message + " (actual='" + actual +
                                 "', expected='" + expected + "')");
    }
}

void requireEqual(std::size_t actual,
                  std::size_t expected,
                  const std::string& message) {
    if (actual != expected) {
        throw std::runtime_error(message + " (actual=" +
                                 std::to_string(actual) + ", expected=" +
                                 std::to_string(expected) + ")");
    }
}

void runTest(const TestCase& test) {
    try {
        test.body();
        ++passed;
        std::cout << "[PASS] " << test.name << '\n';
    } catch (const std::exception& error) {
        ++failed;
        std::cout << "[FAIL] " << test.name << ": " << error.what() << '\n';
    }
}

class TemporaryDirectory {
public:
    explicit TemporaryDirectory(std::string suffix)
        : path_(std::filesystem::temp_directory_path() /
                ("cpp_chatroom_test_" + suffix)) {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
        std::filesystem::create_directories(path_);
    }

    ~TemporaryDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    const std::string string() const { return path_.string(); }

private:
    std::filesystem::path path_;
};

void testEncodeDecodePlainText() {
    const std::string original = "Alice_123-hello.world~";
    requireEqual(chat::decodeField(chat::encodeField(original)), original,
                 "plain text should survive encoding");
}

void testEncodeDecodeChineseAndPunctuation() {
    const std::string original = "你好，聊天室！|百分号%换行\n第二行";
    requireEqual(chat::decodeField(chat::encodeField(original)), original,
                 "UTF-8 and reserved characters should survive encoding");
}

void testEncodeDoesNotLeaveDelimiter() {
    const std::string encoded = chat::encodeField("a|b|c");
    require(encoded.find('|') == std::string::npos,
            "encoded field must not contain protocol delimiter");
}

void testDecodeMalformedEscapeIsStable() {
    requireEqual(chat::decodeField("hello%QZworld"), "hello%QZworld",
                 "invalid escape should be retained literally");
}

void testPackUnpackEmptyArguments() {
    const std::string wire = chat::pack("PING");
    chat::ProtocolMessage message;
    require(chat::unpack(wire, message), "PING should parse");
    requireEqual(message.command, "PING", "command should match");
    requireEqual(message.args.size(), 0, "PING has no arguments");
}

void testPackUnpackMultipleArguments() {
    const std::vector<std::string> args{"alice", "hello world", "你好"};
    chat::ProtocolMessage message;
    require(chat::unpack(chat::pack("PRIVATE", args), message),
            "private command should parse");
    requireEqual(message.command, "PRIVATE", "command should match");
    requireEqual(message.args.size(), args.size(), "argument count should match");
    for (std::size_t index = 0; index < args.size(); ++index) {
        requireEqual(message.args[index], args[index], "argument should round trip");
    }
}

void testUnpackRejectsEmptyCommand() {
    chat::ProtocolMessage message;
    require(!chat::unpack("|alice|hello", message),
            "empty command should be rejected");
}

void testUnpackPreservesEmptyArgument() {
    chat::ProtocolMessage message;
    require(chat::unpack("NOTICE||joined", message),
            "empty middle argument should parse");
    requireEqual(message.args.size(), 2, "two fields should be returned");
    require(message.args[0].empty(), "first argument should be empty");
}

void testUsernameBoundary() {
    require(chat::validUsername("abc"), "three-character name is valid");
    require(chat::validUsername("abcdefghijklmnopqrst"),
            "twenty-character name is valid");
    require(!chat::validUsername("ab"), "two-character name is invalid");
    require(!chat::validUsername("abcdefghijklmnopqrstu"),
            "twenty-one-character name is invalid");
}

void testUsernameCharacterRules() {
    require(chat::validUsername("user_01"), "underscore is allowed");
    require(chat::validUsername("user-01"), "hyphen is allowed");
    require(!chat::validUsername("user.name"), "dot is not allowed");
    require(!chat::validUsername("user name"), "space is not allowed");
}

void testPasswordBoundary() {
    require(!chat::validPassword("12345"), "five-character password is invalid");
    require(chat::validPassword("123456"), "six-character password is valid");
    require(chat::validPassword(std::string(64, 'x')),
            "sixty-four-character password is valid");
    require(!chat::validPassword(std::string(65, 'x')),
            "sixty-five-character password is invalid");
}

void testTrim() {
    requireEqual(chat::trim("  hello world \r\n"), "hello world",
                 "trim should remove surrounding whitespace");
    require(chat::trim(" \t\n").empty(), "whitespace-only text becomes empty");
}

void testSplit() {
    const auto fields = chat::split("one,two,three", ',');
    requireEqual(fields.size(), 3, "split should return three fields");
    requireEqual(fields[1], "two", "middle field should be correct");
}

void testSplitTrailingEmptyField() {
    const auto fields = chat::split("one,two,", ',');
    requireEqual(fields.size(), 3, "trailing delimiter should create empty field");
    require(fields.back().empty(), "last field should be empty");
}

void testLower() {
    requireEqual(chat::lower("HeLLo-123"), "hello-123",
                 "ASCII letters should be lowercased");
}

void testShorten() {
    requireEqual(chat::shorten("abcdefgh", 5), "ab...",
                 "long text should be shortened with ellipsis");
    requireEqual(chat::shorten("abc", 5), "abc", "short text should be unchanged");
    requireEqual(chat::shorten("abcdef", 2), "ab",
                 "tiny maximum should return a prefix");
}

void testRoleConversion() {
    requireEqual(chat::roleToString(chat::Role::Admin), "admin",
                 "admin role should serialize");
    require(chat::stringToRole("admin") == chat::Role::Admin,
            "admin role should deserialize");
    require(chat::stringToRole("user") == chat::Role::User,
            "user role should deserialize");
}

void testMessageTypeConversion() {
    requireEqual(chat::messageTypeToString(chat::MessageType::Private), "private",
                 "private type should serialize");
    require(chat::stringToMessageType("group") == chat::MessageType::Group,
            "group type should deserialize");
}

void testPasswordHashDeterministic() {
    requireEqual(chat::hashPassword("sample-password"),
                 chat::hashPassword("sample-password"),
                 "same input should produce same demonstration hash");
}

void testPasswordHashChangesWithInput() {
    require(chat::hashPassword("password-one") !=
            chat::hashPassword("password-two"),
            "different sample passwords should normally have different hashes");
}

void testStorageInitializationCreatesAdmin() {
    TemporaryDirectory directory("admin");
    chat::Storage storage(directory.string());
    std::string error;
    require(storage.initialize(error), "storage should initialize: " + error);
    chat::User admin;
    require(storage.findUser("admin", admin), "default admin should exist");
    require(admin.role == chat::Role::Admin, "default account should be admin");
}

void testStorageInitializationIsRepeatable() {
    TemporaryDirectory directory("repeat");
    chat::Storage storage(directory.string());
    std::string error;
    require(storage.initialize(error), "first initialization should succeed");
    require(storage.initialize(error), "second initialization should succeed");
    chat::User admin;
    require(storage.findUser("admin", admin), "admin should remain present");
}

void testStorageAddAndFindUser() {
    TemporaryDirectory directory("user");
    chat::Storage storage(directory.string());
    std::string error;
    require(storage.initialize(error), "storage should initialize");
    chat::User user{"alice", chat::hashPassword("secret1"), chat::Role::User};
    require(storage.addUser(user, error), "user should be added: " + error);
    chat::User loaded;
    require(storage.findUser("alice", loaded), "added user should be found");
    requireEqual(loaded.passwordHash, user.passwordHash, "stored hash should match");
}

void testStorageRejectsDuplicateUser() {
    TemporaryDirectory directory("duplicate");
    chat::Storage storage(directory.string());
    std::string error;
    require(storage.initialize(error), "storage should initialize");
    chat::User user{"alice", chat::hashPassword("secret1"), chat::Role::User};
    require(storage.addUser(user, error), "first registration should succeed");
    require(!storage.addUser(user, error), "duplicate registration should fail");
}

void testStorageAppendAndReadGroupMessage() {
    TemporaryDirectory directory("group_message");
    chat::Storage storage(directory.string());
    std::string error;
    require(storage.initialize(error), "storage should initialize");
    chat::Message message{1, "2026-12-19 10:00:00", chat::MessageType::Group,
                          "alice", "*", "hello everyone"};
    require(storage.appendMessage(message, error), "message should be appended");
    const auto history = storage.historyFor("alice", "group", "", 20);
    requireEqual(history.size(), 1, "one group message should be returned");
    requireEqual(history.front().content, "hello everyone", "content should match");
}

void testStoragePrivateHistoryIsScopedToParticipants() {
    TemporaryDirectory directory("private_scope");
    chat::Storage storage(directory.string());
    std::string error;
    require(storage.initialize(error), "storage should initialize");
    chat::Message first{1, "time-1", chat::MessageType::Private,
                        "alice", "bob", "secret"};
    chat::Message second{2, "time-2", chat::MessageType::Private,
                         "carol", "dave", "other"};
    require(storage.appendMessage(first, error), "first message should append");
    require(storage.appendMessage(second, error), "second message should append");
    const auto history = storage.historyFor("alice", "private", "bob", 20);
    requireEqual(history.size(), 1, "only selected conversation should be returned");
    requireEqual(history.front().content, "secret", "selected message should match");
}

void testStoragePrivateHistoryWorksInReverseDirection() {
    TemporaryDirectory directory("private_reverse");
    chat::Storage storage(directory.string());
    std::string error;
    require(storage.initialize(error), "storage should initialize");
    chat::Message message{1, "time", chat::MessageType::Private,
                          "bob", "alice", "reply"};
    require(storage.appendMessage(message, error), "message should append");
    const auto history = storage.historyFor("alice", "private", "bob", 20);
    requireEqual(history.size(), 1, "reverse direction should be included");
}

void testStorageHistoryLimit() {
    TemporaryDirectory directory("limit");
    chat::Storage storage(directory.string());
    std::string error;
    require(storage.initialize(error), "storage should initialize");
    for (std::uint64_t id = 1; id <= 5; ++id) {
        chat::Message message{id, "time", chat::MessageType::Group,
                              "alice", "*", "message-" + std::to_string(id)};
        require(storage.appendMessage(message, error), "message should append");
    }
    const auto history = storage.historyFor("alice", "group", "", 2);
    requireEqual(history.size(), 2, "limit should cap returned history");
    requireEqual(history.front().content, "message-4", "newest subset should be kept");
}

void testStorageClearPrivateConversation() {
    TemporaryDirectory directory("clear_private");
    chat::Storage storage(directory.string());
    std::string error;
    require(storage.initialize(error), "storage should initialize");
    chat::Message ab{1, "t1", chat::MessageType::Private, "alice", "bob", "ab"};
    chat::Message ac{2, "t2", chat::MessageType::Private, "alice", "carol", "ac"};
    require(storage.appendMessage(ab, error), "first message should append");
    require(storage.appendMessage(ac, error), "second message should append");
    require(storage.clearHistory("alice", "private", "bob", error),
            "clear should succeed: " + error);
    const auto history = storage.historyFor("alice", "all", "", 20);
    requireEqual(history.size(), 1, "unrelated conversation should remain");
    requireEqual(history.front().recipient, "carol", "remaining peer should be carol");
}

void testStorageClearGroupMessages() {
    TemporaryDirectory directory("clear_group");
    chat::Storage storage(directory.string());
    std::string error;
    require(storage.initialize(error), "storage should initialize");
    chat::Message group{1, "t1", chat::MessageType::Group, "alice", "*", "group"};
    chat::Message direct{2, "t2", chat::MessageType::Private, "alice", "bob", "direct"};
    require(storage.appendMessage(group, error), "group should append");
    require(storage.appendMessage(direct, error), "private should append");
    require(storage.clearHistory("alice", "group", "", error),
            "group clear should succeed");
    const auto history = storage.historyFor("alice", "all", "", 20);
    requireEqual(history.size(), 1, "private message should remain");
    require(history.front().type == chat::MessageType::Private,
            "remaining message should be private");
}

void testTimestampHasExpectedShape() {
    const std::string timestamp = chat::nowText();
    require(timestamp.size() == 19, "timestamp should have 19 characters");
    require(timestamp[4] == '-' && timestamp[7] == '-' &&
            timestamp[10] == ' ' && timestamp[13] == ':' &&
            timestamp[16] == ':', "timestamp separators should be correct");
}

} // namespace

int main() {
    const std::vector<TestCase> tests{
        {"protocol: plain text encode/decode", testEncodeDecodePlainText},
        {"protocol: Chinese and punctuation encode/decode", testEncodeDecodeChineseAndPunctuation},
        {"protocol: encoded delimiter protection", testEncodeDoesNotLeaveDelimiter},
        {"protocol: malformed escape stability", testDecodeMalformedEscapeIsStable},
        {"protocol: empty argument pack/unpack", testPackUnpackEmptyArguments},
        {"protocol: multiple argument pack/unpack", testPackUnpackMultipleArguments},
        {"protocol: reject empty command", testUnpackRejectsEmptyCommand},
        {"protocol: preserve empty argument", testUnpackPreservesEmptyArgument},
        {"validation: username length boundaries", testUsernameBoundary},
        {"validation: username character rules", testUsernameCharacterRules},
        {"validation: password length boundaries", testPasswordBoundary},
        {"utility: trim whitespace", testTrim},
        {"utility: split fields", testSplit},
        {"utility: split trailing empty field", testSplitTrailingEmptyField},
        {"utility: lowercase conversion", testLower},
        {"utility: shorten text", testShorten},
        {"model: role conversion", testRoleConversion},
        {"model: message type conversion", testMessageTypeConversion},
        {"utility: deterministic demonstration hash", testPasswordHashDeterministic},
        {"utility: hash changes with input", testPasswordHashChangesWithInput},
        {"storage: initialize default administrator", testStorageInitializationCreatesAdmin},
        {"storage: repeat initialization", testStorageInitializationIsRepeatable},
        {"storage: add and find user", testStorageAddAndFindUser},
        {"storage: reject duplicate user", testStorageRejectsDuplicateUser},
        {"storage: append and read group message", testStorageAppendAndReadGroupMessage},
        {"storage: private history participant scope", testStoragePrivateHistoryIsScopedToParticipants},
        {"storage: private history reverse direction", testStoragePrivateHistoryWorksInReverseDirection},
        {"storage: history result limit", testStorageHistoryLimit},
        {"storage: clear selected private conversation", testStorageClearPrivateConversation},
        {"storage: clear group messages", testStorageClearGroupMessages},
        {"utility: timestamp format", testTimestampHasExpectedShape}
    };

    std::cout << "Running " << tests.size() << " ChatRoom tests...\n";
    for (const auto& test : tests) runTest(test);
    std::cout << "\nTest summary: " << passed << " passed, "
              << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
