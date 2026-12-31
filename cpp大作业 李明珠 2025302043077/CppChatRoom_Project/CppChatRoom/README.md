# C++ 即时通信聊天室（课程设计）

## 1. 功能
- 普通用户注册、登录；同一账号不允许重复在线。
- 管理员查看在线用户。
- 多客户端 TCP 群聊与私聊。
- 私聊对象离线时仍保存消息，登录后可查历史。
- 查询全部、群聊、指定私聊会话记录。
- 删除指定范围的会话记录（执行前二次确认）。
- 服务端并发处理客户端；用户与消息保存在本地数据文件。

## 2. 开发环境
- C++17
- CMake 3.16+
- Windows：Visual Studio 2019/2022 或 MinGW；自动链接 Winsock。
- Linux：GCC/Clang；需要 pthread。

## 3. 编译

项目包含独立的自动化测试程序 `chatroom_tests`。当前 C++ 文件总计约 1590 行（包含测试代码），其中测试程序覆盖协议编码、输入校验、工具函数和文件存储等模块。
在项目根目录：
```bash
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```
Linux 也可以：
```bash
g++ -std=c++17 -pthread -Iinclude src/common/*.cpp src/server/*.cpp -o chat_server
g++ -std=c++17 -pthread -Iinclude src/common/*.cpp src/client/*.cpp -o chat_client
```

### 测试说明

编译完成后执行：

```bash
ctest --test-dir build --output-on-failure
```

也可以直接运行 `build/chatroom_tests`（Windows 通常为 `build\Release\chatroom_tests.exe`，具体取决于生成器）。测试程序会输出每项 PASS/FAIL 和汇总。测试通过只说明自动化覆盖的模块测试通过；还应按下文步骤用两个以上客户端进行人工联调。

## 4. 运行
先启动服务端：
```bash
./chat_server 54000 data
```
再启动多个客户端窗口：
```bash
./chat_client 127.0.0.1 54000
```
Windows 下将可执行文件名替换为 `chat_server.exe` / `chat_client.exe`。

首次启动自动创建管理员：
- 用户名：admin
- 密码：admin123

请在课程演示前修改默认管理员密码（当前版本通过重新初始化数据文件实现；正式系统应提供管理员改密功能）。

## 5. 客户端命令
```text
register alice pass123
login alice pass123
group 大家好
pm bob 你好
online
history all
history group
history private bob
clear group
clear private bob
clear all
help
quit
```
用户名限制为 3-20 位英文字母、数字、下划线或连字符；密码长度 6-64 位；消息最大 2000 字符。

## 6. 数据文件
`data/users.db`：用户名、密码摘要、角色。
`data/messages.db`：消息编号、时间、类型、发送者、接收者、内容。
数据字段采用百分号编码，避免分隔符和换行破坏记录。

## 7. 重要说明
这是教学演示项目，不是可直接部署到公网的生产级即时通信软件。
- 当前密码摘要采用 FNV-1a 风格的非密码学哈希，仅用于演示数据持久化流程；生产环境应使用 Argon2id、bcrypt 或 PBKDF2，并加入随机盐。
- TCP 通信未加 TLS；公网使用必须增加 TLS、身份认证、限流和输入审计。
- 消息历史文件由服务端统一管理；`clear` 是全局物理删除指定范围记录，演示时请使用测试数据。
- 默认管理员凭据必须在正式提交前修改。
