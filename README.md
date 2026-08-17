# 叶菜一体机（机械创新设计大赛）

> 基于 **RK3568 + STM32F407 (FreeRTOS)** 的叶菜智能采收一体机 · 机创大赛项目

## 项目简介

面向叶菜类蔬菜的智能采收一体机，采用 "RK3568 边缘计算视觉 + STM32F407 实时电控" 双主控架构：

- **视觉识别**：RK3568 运行 RKNN 模型（Paddle 检测模型），识别叶菜位置与成熟度
- **运动控制**：STM32F407 + FreeRTOS 驱动直流电机、舵机等执行机构
- **辅助方案**：MaixPy（K 系列开发板）轻量视觉方案

## 目录结构

| 目录 | 说明 |
|---|---|
| `JC/` | 主方案工程（RK3568 视觉 + STM32F407 电控） |
| `JC/finalproject` | 综合工程 |
| `JC/leaf_detection` | 叶菜检测（模型训练/推理） |
| `JC/motor_driver` | 直流电机驱动 |
| `JC/Servo_control` | 舵机控制 |
| `JC/RJ` | 视觉相关（RJ = 视觉识别） |
| `JC/xunlian` | 模型训练资料 |
| `JC/叶菜视觉.zip` | 视觉模型数据（Git LFS 存储） |
| `JC/camera_model.pd*` | Paddle 相机模型（参数 + 结构） |
| `机创大赛/` | 校赛阶段资料 |
| `机创大赛/maixpy` | MaixPy 轻量视觉方案 |
| `机创大赛/代码+模型(视觉)` | 视觉代码与模型 |
| `机创大赛/叶菜一体机-校赛-模型` | 整机三维模型（SLDPRT） |
| `机创大赛/直流电机驱动` | 电机驱动资料 |
| `机创大赛/电控文档.docx` | 电控设计文档 |

## 技术栈

- 主控 1：RK3568（RKNN 推理、Paddle 模型）
- 主控 2：STM32F407（FreeRTOS 实时控制）
- 视觉辅助：MaixPy（K210/K230）
- 机械：叶菜一体机整机模型（SolidWorks）

## 说明

- `rknn_model_zoo-2.2.0.zip` 为 RKNN 官方模型库，未随仓库上传，可到 [airockchip/rknn_model_zoo](https://github.com/airockchip/rknn_model_zoo) 下载
- `叶菜视觉.zip` 通过 Git LFS 存储，克隆仓库需安装 git-lfs

## 许可证

比赛作品，保留所有权利。
