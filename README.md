# software

#### 介绍
基于NRF52832的肌电检测仪从机 - 集成FreeRTOS和BLE功能 2025/11/12

#### 软件架构
软件架构说明
- 基于FreeRTOS的实时操作系统
- NRF52832蓝牙低功耗通信
- IMU零漂补偿功能
- 肌电信号检测与处理

#### 安装教程

1. 克隆仓库到本地
2. 配置开发环境(NRF52 SDK + GCC)
3. 编译并烧录到设备

#### 使用说明

1. 功能实现代码在function.c中
2. IMU零漂补偿功能支持Flash参数保存
3. BLE支持多角色连接
4. 支持断连恢复架构

#### 参与贡献

1.  Fork 本仓库
2.  新建 Feat_xxx 分支
3.  提交代码
4.  新建 Pull Request

#### 更新日志
- v4.3: 增强IMU零偏矫正功能，添加Flash存储参数支持
- v4.2: 实现IMU零漂补偿功能
- v4.1: 集成BLE多角色功能
- v4.0: 基础FreeRTOS架构

#### 特技

1.  使用 Readme\_XXX.md 来支持不同的语言，例如 Readme\_en.md, Readme\_zh.md
2.  Gitee 官方博客 [blog.gitee.com](https://blog.gitee.com)
3.  你可以 [https://gitee.com/explore](https://gitee.com/explore) 这个地址来了解 Gitee 上的优秀开源项目
4.  [GVP](https://gitee.com/gvp) 全称是 Gitee 最有价值开源项目，是综合评定出的优秀开源项目
5.  Gitee 官方提供的使用手册 [https://gitee.com/help](https://gitee.com/help)
6.  Gitee 封面人物是一档用来展示 Gitee 会员风采的栏目 [https://gitee.com/gitee-stars/](https://gitee.com/gitee-stars/)