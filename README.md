# MPQEditor-cli

Windows x64 command-line tool for listing, extracting and editing individual MPQ archives.
Built with [StormLib](https://github.com/ladislav-zezula/StormLib/releases/tag/v9.40).
This is an independent project. No game files are included.

## 使用

在 PowerShell 进入带有 `MPQEditor-cli.exe` 的目录。以下示例使用临时创建的测试包，所有操作均可离线执行。

```powershell
.\MPQEditor-cli.exe --version
Set-Content -LiteralPath input.txt -Value 'hello'
.\MPQEditor-cli.exe create demo.mpq
.\MPQEditor-cli.exe add demo.mpq 'demo/hello.txt' input.txt
.\MPQEditor-cli.exe list demo.mpq '*.txt'
.\MPQEditor-cli.exe extract demo.mpq 'demo/hello.txt' result.txt
Set-Content -LiteralPath input.txt -Value 'updated'
.\MPQEditor-cli.exe replace demo.mpq 'demo/hello.txt' input.txt
.\MPQEditor-cli.exe rename demo.mpq 'demo/hello.txt' 'demo/new.txt'
.\MPQEditor-cli.exe remove demo.mpq 'demo/new.txt'
```

| 命令 | 用途 |
| --- | --- |
| `list ARCHIVE [MASK]` | 只读枚举，每行一个包内路径，支持 StormLib 通配符 |
| `extract ARCHIVE MEMBER OUTPUT` | 导出单个成员到指定文件，父目录须存在，拒绝覆盖 |
| `create ARCHIVE` | 创建带内部文件清单的 MPQ v1，拒绝覆盖 |
| `add ARCHIVE MEMBER INPUT` | 从本地文件添加新成员 |
| `replace ARCHIVE MEMBER INPUT` | 替换已有成员，缺失时返回错误 |
| `rename ARCHIVE MEMBER NEW_MEMBER` | 修改包内路径 |
| `remove ARCHIVE MEMBER` | 删除包内成员，不主动压缩整理档案 |

退出码为 0 表示成功，1 表示操作失败，2 表示参数错误。无匹配项时 list 成功且输出为空。

### 限制与数据保护

- 编辑会先复制整包到同目录，写入并关闭成功后替换原文件。需要额外磁盘空间。请保留独立备份，避免并发写入。
- 使用 Windows Unicode 文件路径，包内路径按 UTF-8 处理。旧档案的非 UTF-8 名称可能无法正确显示。
- 每次打开一个独立 MPQ。未合并游戏补丁优先级，也未选择特定语言变体。无完整文件清单时可能显示占位名称。
- 新建包采用 MPQ v1，容量低于 4 GiB，初始文件表按 4096 个条目申请，内部文件也占条目。
- 编辑会改变档案内容，可能使原签名失效。请在副本上试用。

## Build and test

Requires Windows, MSVC with the C++ desktop workload, Windows SDK, CMake 3.24+,
Git and PowerShell 7 for tests. The first configure downloads StormLib v9.40.
Use a CMake version that supports the installed Visual Studio generator.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix dist
.\dist\MPQEditor-cli.exe --help
```

For an existing StormLib checkout, add
`-DFETCHCONTENT_SOURCE_DIR_STORMLIB=D:/Developer/Workspace/StormLib` to the configure command.
This overrides the pinned release. Use a separate build directory when switching sources.

## License

MIT. StormLib is linked statically and retains its own license. The install step copies
both license files to the distribution directory. Windows CI publishes a downloadable build artifact.
