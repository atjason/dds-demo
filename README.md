# DDS 示例应用

这是一个使用 Fast DDS 的跨平台示例应用，演示了 DDS 的典型用法，包括 Topic（发布/订阅）、Service（请求/响应）和 Action（异步操作）。

## 项目结构

```
dds-demo/
├── idl/                          # IDL 定义文件
│   ├── HelloWorld.idl           # Topic 数据类型
│   ├── CalculatorService.idl    # Service 定义
│   └── RobotAction.idl          # Action 定义
├── cpp/                         # C++ 发布者代码
│   └── publisher/
│       ├── TopicPublisher.cpp  # Topic 发布者
│       ├── ServiceServer.cpp   # Service 服务器
│       └── ActionServer.cpp    # Action 服务器
├── python/                      # Python 订阅者代码
│   ├── subscriber/
│   │   ├── topic_subscriber.py # Topic 订阅者
│   │   ├── service_client.py   # Service 客户端
│   │   └── action_client.py    # Action 客户端
│   └── requirements.txt
├── CMakeLists.txt              # 主构建文件
└── README.md                   # 本文件
```

## 依赖项

### macOS

```bash
# 使用 Homebrew 安装 Fast DDS
brew install fastdds

# 或者从源码编译
git clone https://github.com/eProsima/Fast-DDS.git
cd Fast-DDS
mkdir build && cd build
cmake .. -DCMAKE_INSTALL_PREFIX=/usr/local
make -j$(sysctl -n hw.ncpu)
sudo make install
```

### Ubuntu

```bash
# 添加 eProsima 仓库
sudo apt-get update
sudo apt-get install -y software-properties-common
sudo add-apt-repository ppa:eprosima/eprosima-fastdds
sudo apt-get update

# 安装 Fast DDS
sudo apt-get install -y libfastrtps2-dev fastddsgen

# 安装 Python 绑定
pip3 install fastdds
```

## 编译

### 1. 创建构建目录

```bash
mkdir build
cd build
```

### 2. 配置 CMake

```bash
cmake ..
```

### 3. 编译

```bash
make -j$(nproc)  # Linux
# 或
make -j$(sysctl -n hw.ncpu)  # macOS
```

编译完成后，可执行文件位于 `build/` 目录：
- `topic_publisher` - Topic 发布者
- `service_server` - Service 服务器
- `action_server` - Action 服务器

### 4. 生成 Python 绑定

Fast DDS Python 绑定需要额外的步骤。对于每个 IDL 文件，需要：

```bash
# 生成 C++ 代码和 SWIG 接口文件
fastddsgen -typeros2 idl/HelloWorld.idl
fastddsgen -typeros2 idl/CalculatorService.idl
fastddsgen -typeros2 idl/RobotAction.idl

# 编译 Python 模块（需要 SWIG 和 CMake）
# 每个 IDL 文件会生成一个 CMakeLists.txt，在其中运行：
cd HelloWorld  # 或其他生成的目录
cmake .
make
# 这会生成 HelloWorld.py 和 _HelloWorldWrapper.so

# 将生成的 Python 模块复制到 python/generated/ 目录
```

**注意**: 完整的 Python 绑定生成过程比较复杂。建议参考 [Fast DDS Python 文档](https://fast-dds.docs.eprosima.com/en/latest/fastdds/getting_started/simple_python_app/simple_python_app.html) 了解详细步骤。

或者，您可以使用预编译的 Fast DDS Python 包（如果可用）：
```bash
pip3 install fastdds
```

生成的 Python 代码应位于 `python/generated/` 目录。

## 运行示例

### 示例 1: Topic 发布/订阅

**终端 1 - 运行 C++ 发布者：**
```bash
cd build
./topic_publisher
```

**终端 2 - 运行 Python 订阅者：**
```bash
cd python
export PYTHONPATH=$PYTHONPATH:$(pwd)/generated:$(pwd)
python3 subscriber/topic_subscriber.py
```

**预期输出：**
- 发布者会每秒发布一条消息，共 10 条
- 订阅者会接收并打印这些消息

### 示例 2: Service 请求/响应

**终端 1 - 运行 C++ Service 服务器：**
```bash
cd build
./service_server
```

**终端 2 - 运行 Python Service 客户端：**
```bash
cd python
export PYTHONPATH=$PYTHONPATH:$(pwd)/generated:$(pwd)
python3 subscriber/service_client.py
```

**预期输出：**
- 客户端发送多个计算请求（加法、减法、乘法、除法）
- 服务器处理请求并返回结果
- 包括除零错误的处理

### 示例 3: Action 异步操作

**终端 1 - 运行 C++ Action 服务器：**
```bash
cd build
./action_server
```

**终端 2 - 运行 Python Action 客户端：**
```bash
cd python
export PYTHONPATH=$PYTHONPATH:$(pwd)/generated:$(pwd)
python3 subscriber/action_client.py
```

**预期输出：**
- 客户端发送机器人移动目标
- 服务器发送进度反馈（Feedback）
- 服务器完成后发送结果（Result）

## 代码说明

### Topic（发布/订阅）

- **C++ 发布者** (`cpp/publisher/TopicPublisher.cpp`): 创建 Publisher 和 DataWriter，定期发布 HelloWorld 消息
- **Python 订阅者** (`python/subscriber/topic_subscriber.py`): 创建 Subscriber 和 DataReader，监听并打印消息

### Service（请求/响应）

- **C++ 服务器** (`cpp/publisher/ServiceServer.cpp`): 监听 CalculatorRequest，计算并返回 CalculatorResponse
- **Python 客户端** (`python/subscriber/service_client.py`): 发送计算请求并接收响应

### Action（异步操作）

- **C++ 服务器** (`cpp/publisher/ActionServer.cpp`): 接收 RobotGoal，发送 RobotFeedback，完成后发送 RobotResult
- **Python 客户端** (`python/subscriber/action_client.py`): 发送目标，监听反馈和结果

## 注意事项

1. **Python 路径**: 确保将 `python/generated` 目录添加到 `PYTHONPATH`，以便 Python 脚本可以导入生成的类型定义

2. **Fast DDS 版本**: 本项目需要 Fast DDS 2.0.0 或更高版本

3. **网络配置**: 默认使用 Domain ID 0。如果网络中有其他 DDS 应用，可能需要调整 Domain ID

4. **权限**: 在某些系统上，可能需要适当的网络权限才能使用 DDS 通信

## 故障排除

### 问题：找不到 fastddsgen

**解决方案：**
- macOS: `brew install fastdds` 或确保 fastddsgen 在 PATH 中
- Ubuntu: `sudo apt-get install fastddsgen`

### 问题：Python 导入错误

**解决方案：**
```bash
export PYTHONPATH=$PYTHONPATH:$(pwd)/python/generated:$(pwd)
```

### 问题：编译错误 - 找不到 Fast DDS

**解决方案：**
- 确保 Fast DDS 已正确安装
- 设置 `CMAKE_PREFIX_PATH` 指向 Fast DDS 安装目录：
  ```bash
  cmake -DCMAKE_PREFIX_PATH=/usr/local ..
  ```

## 许可证

本项目仅用于示例和教学目的。
