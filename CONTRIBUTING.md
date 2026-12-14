# Contributing · 参与维护

Please open a focused issue with the lab number, board revision, firmware commit, compiler and reproduction steps. Include the expected result and the smallest relevant log. Remove names, serial numbers, tokens and unrelated course material. Distinguish simulated signals from instrument readings.

修改前先确认实验编号和板型。硬件记录建议使用[实测模板](docs/hardware.md)。文档、勘误、移植记录和测量结果同样欢迎。

1. Create a branch for one change. Keep new examples independent and document the pin assignment, dependencies, expected output and failure paths.
2. Add a focused regression test. Run the commands in the [README](README.md) and `python tools/check.py`. If testing on hardware, record the exact image and inputs. Mark any unavailable checks.
3. Open a pull request outlining what changed and how to reproduce it. Do not commit generated binaries, IDE user state, vendor SDKs or personal logs.

The main workflow runs tests on pushes and pull requests with read-only repository access. A separate publication job runs only on the original repository after successful verification of a main-branch push with a dedicated release commit. Only the repository maintainer should publish a version.
