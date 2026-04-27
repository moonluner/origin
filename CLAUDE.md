# HelloQtCMake 项目设计文档

## 一、项目概述

**项目名：** HelloQtCMake Player  
**技术栈：** C++17 / Qt6 / FFmpeg 6.0 / OpenGL  
**构建系统：** CMake 3.16+（Ninja / NMake + MSVC）

**目标：** 使用 FFmpeg 解码视频，通过 Qt 界面 + OpenGL 渲染，实现一个功能完整的本地视频播放器。

---

## 二、整体架构

```
┌──────────────────────────────────────────────┐
│              QApplication (main.cpp)          │
│                                              │
│  ┌────────────────────────────────────────┐  │
│  │            MainWindow                   │  │
│  │                                         │  │
│  │  ┌──────────────────────────────────┐   │  │
│  │  │    VideoWidget (OpenGL 渲染)      │   │  │
│  │  └──────────────────────────────────┘   │  │
│  │  ┌──────────────────────────────────┐   │  │
│  │  │ [播放/暂停] [停止] [===▎===] 时间 │   │  │
│  │  └──────────────────────────────────┘   │  │
│  └──────────────┬───────────────────────────┘  │
│                 │ 信号槽                        │
│  ┌──────────────▼───────────────────────────┐  │
│  │         PlayerController                  │  │
│  │  (状态管理: 播放/暂停/停止/打开文件)       │  │
│  └──────────────┬───────────────────────────┘  │
│                 │ 信号槽                        │
│  ┌──────────────▼───────────────────────────┐  │
│  │         VideoDecoder (QThread)            │  │
│  │  (FFmpeg 解码 + 帧率控制 + 暂停恢复)       │  │
│  └──────────────────────────────────────────┘  │
└──────────────────────────────────────────────┘
```

---

## 三、核心模块

### 3.1 MainWindow — 主窗口

**职责：** 组织界面布局，响应用户操作，连接 PlayerController

**界面结构：**
- 菜单栏：`文件 → 打开`（快捷键 Ctrl+O）
- 中央区域：`VideoWidget`（视频渲染，弹性占据主要空间）
- 底部控制栏：`[播放/暂停] [停止] [进度条 ▁▁▁▁▃▁▁] [00:00 / 02:30]`

**布局方式：**
```
QVBoxLayout (mainLayout)
  ├── VideoWidget (stretch=1)
  └── QHBoxLayout (controlLayout)
        ├── playPauseBtn
        ├── stopBtn
        ├── progressSlider (stretch=1)
        └── timeLabel
```

### 3.2 PlayerController — 播放器控制器

**职责：** 统一管理播放器状态，解耦 UI 和解码器

**功能：**
- 管理 VideoDecoder 的创建和销毁
- 转发解码器信号给 UI（时长、进度、完成、错误）
- 提供 `play()` / `pause()` / `resume()` / `stop()` / `openFile()` 接口

### 3.3 VideoDecoder — 视频解码线程

**继承：** `QThread`

**职责：** 后台线程中使用 FFmpeg 解码视频文件，逐帧发送给 VideoWidget

**核心流程：**
```
setFilePath(path)
play() → start()
  │
  ▼
initFFmpeg() ──→ 打开文件、查找视频流、创建解码器、发送 sigDuration
  │
  ▼
av_read_frame() 循环
  │
  ▼
avcodec_send/receive ──→ 解码为 AVFrame
  │
  ▼
syncVideoFrame(pts) ──→ 基于 PTS 控制播放节奏
  │
  ▼
emit sigFrameReady(frame) ──→ 发送帧到 VideoWidget
emit sigProgress(currentMs, totalMs) ──→ 发送进度
  │
  ▼
暂停: QWaitCondition 等待 ──→ resume() 唤醒
  │
  ▼
播放结束 / 停止 → emit sigFinished() → 清理资源
```

**关键设计：**
- `volatile bool m_isStop` / `m_isPaused` 控制线程状态
- `QWaitCondition` 实现暂停/恢复
- 基于 PTS 做帧率控制（`av_gettime()` 计算延迟）
- 析构时 `stop()` + `wait()` 确保线程安全退出

### 3.4 VideoWidget — OpenGL 视频渲染

**继承：** `QOpenGLWidget` + `QOpenGLFunctions`

**渲染方式：** YUV 纹理直接渲染（Y/U/V 三个独立纹理）
- Fragment Shader 中完成 YUV → RGB 色彩转换
- 避免 CPU 端格式转换

**帧队列管理：**
- `QQueue<AVFrame*>` 最大 30 帧
- 超限丢弃最旧帧，防止内存溢出
- `QMutex` 保护队列，防止解码线程与 UI 线程冲突

**信号槽连接：**
```
PlayerController 管理：
  VideoDecoder::sigFrameReady ──→ VideoWidget::appendFrame
  VideoDecoder::sigDuration   ──→ MainWindow::onDurationChanged
  VideoDecoder::sigProgress   ──→ MainWindow::onPositionChanged
  VideoDecoder::sigFinished   ──→ MainWindow::onPlaybackFinished
  VideoDecoder::sigError      ──→ MainWindow::onError
```

---

## 四、文件清单

| 文件                     | 说明                              |
| ----------------------- | --------------------------------- |
| [CMakeLists.txt](CMakeLists.txt)     | CMake 构建配置                    |
| [main.cpp](main.cpp)                 | 程序入口，设置应用信息              |
| [mainwindow.h/cpp](mainwindow.h)    | 主窗口：菜单栏、控制栏、文件对话框   |
| [playercontroller.h/cpp](playercontroller.h) | 播放器状态管理控制器            |
| [videowidget.h/cpp](videowidget.h)  | OpenGL YUV 视频渲染控件            |
| [videodecoder.h/cpp](videodecoder.h) | FFmpeg 解码线程（含帧率控制、暂停）  |

---

## 五、构建依赖

| 依赖      | 版本    | 组件                                       |
| --------- | ------- | ------------------------------------------ |
| CMake     | ≥ 3.16  | 构建系统                                    |
| Qt6       | ≥ 6.0   | Core, Widgets, OpenGLWidgets                |
| FFmpeg    | 6.0     | avformat, avcodec, swscale, swresample, avutil |
| MSVC      | —       | Windows 编译器                              |

---

## 六、已实现功能

- [x] 文件选择对话框（QFileDialog，支持多种视频格式）
- [x] 播放 / 暂停 / 停止控制
- [x] 进度条实时更新
- [x] 时间显示（当前时间 / 总时长）
- [x] 错误提示（QMessageBox）
- [x] OpenGL YUV 纹理渲染
- [x] FFmpeg 解码 + PTS 帧率控制
- [x] 暂停/恢复（QWaitCondition）
- [x] 帧队列限流（最大 30 帧）
- [x] PlayerController 解耦架构

## 七、待完善

- [ ] 音频播放（FFmpeg 音频解码 + Qt QAudioSink）
- [ ] 进度条拖拽 seek（点击跳转）
- [ ] 音量控制
- [ ] 全屏播放
- [ ] 播放列表
- [ ] 代码注释完善
