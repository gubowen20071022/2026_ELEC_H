# MSP430项目Workflow完整指南

## 📚 文档索引

本项目提供了完整的功能开发和迁移workflow体系，包括三个配套的Claude Code Skills和详细的参考文档。

---

## 🎯 三大Workflow Skills

### 1. `/extract-feature` - 功能提取

**用途：** 在源项目中提取功能信息

**使用场景：** 当你想把其他项目的功能迁移到本项目时，先在源项目中用这个skill

**调用方式：**
```
/extract-feature 超声波避障
```

**输出：** 生成`功能提取_XXX.md`标准文档

**技术文档：** [feature-extraction-template.md](./feature-extraction-template.md)

---

### 2. `/migrate-feature` - 功能迁移

**用途：** 将提取的功能迁移到当前MSP430项目

**使用场景：** 拿着从源项目提取的文档，在本项目中执行迁移

**调用方式：**
```
/migrate-feature

【然后粘贴功能提取文档】
```

**技术文档：** [migration-guide.md](./migration-guide.md)

---

### 3. `/develop-feature` - 功能开发

**用途：** 从零开发新功能

**使用场景：** 当你要添加全新的功能（不是从其他项目迁移）

**调用方式：**
```
/develop-feature 添加红外遥控功能
```

**技术文档：** [development-workflow.md](./development-workflow.md)

---

## 📖 详细参考文档

### 1. [development-workflow.md](./development-workflow.md)

**内容：** 完整的5阶段开发流程

- 阶段1：硬件规划与引脚分配
- 阶段2：时钟配置与资源分配
- 阶段3：驱动层开发
- 阶段4：功能层实现
- 阶段5：集成测试与验证

**适用于：** 从零开发新功能

---

### 2. [feature-extraction-template.md](./feature-extraction-template.md)

**内容：** 标准化的功能信息提取模板

- 10个标准章节
- 硬件需求分析
- 代码文件清单
- 接口函数文档
- 实现细节和配置参数

**适用于：** 源项目中提取功能

---

### 3. [migration-guide.md](./migration-guide.md)

**内容：** 7步迁移流程

- 硬件资源映射
- 代码结构适配
- API接口转换
- 集成验证

**适用于：** 将提取的功能迁移到本项目

---

### 4. [功能迁移使用示例.md](./功能迁移使用示例.md)

**内容：** 完整的使用示例

- 实际对话示例
- 批量迁移技巧
- 常见问题处理

**适用于：** 快速上手和参考

---

## 🔄 三种工作流程

### 流程1：从零开发新功能

```
开始
  ↓
使用 /develop-feature
  ↓
按5个阶段实施：
1. 硬件规划
2. 时钟配置
3. 驱动开发
4. 功能实现
5. 测试验证
  ↓
完成
```

**适合场景：**
- 添加新传感器（无现成代码）
- 开发新算法
- 实现新通信协议

---

### 流程2：从其他项目迁移功能

```
源项目A
  ↓
使用 /extract-feature
  ↓
生成 功能提取_XXX.md
  ↓
目标项目B（本项目）
  ↓
使用 /migrate-feature
  ↓
提供提取文档
  ↓
自动迁移（7步流程）
  ↓
完成
```

**适合场景：**
- 复用其他项目的成熟功能
- STM32 → MSP430迁移
- Arduino → MSP430迁移

---

### 流程3：升级已有功能

```
本项目已有功能v1.0
  ↓
源项目有v2.0
  ↓
在源项目使用 /extract-feature
  ↓
在本项目使用 /migrate-feature
  ↓
选择性升级部分代码
  ↓
完成
```

**适合场景：**
- 功能升级
- Bug修复
- 性能优化

---

## 📁 项目结构说明

```
d:/desktop/ti_msp3507_motor/code_packing/msp_car_code_packing/
│
├── .claude/
│   └── skills/                    ← Claude Code Skills
│       ├── extract-feature/
│       │   └── SKILL.md
│       ├── migrate-feature/
│       │   └── SKILL.md
│       └── develop-feature/
│           └── SKILL.md
│
├── BSP/
│   ├── Drivers/                   ← 设备驱动层
│   ├── Port/MSPM0/                ← 硬件适配层
│   └── Portable/                  ← 应用逻辑层
│
├── development-workflow.md        ← 5阶段开发指南
├── feature-extraction-template.md ← 提取标准模板
├── migration-guide.md             ← 7步迁移流程
├── 功能迁移使用示例.md            ← 实战示例
└── Workflow使用指南.md            ← 本文件
```

---

## 🚀 快速开始

### 场景1：我要添加超声波测距功能（从零开发）

```
步骤1：调用skill
/develop-feature 添加HC-SR04超声波测距功能

步骤2：AI会自动执行5个阶段
- 硬件规划：分配引脚PB0/PB1
- 时钟配置：配置TIMG0
- 驱动开发：创建三层架构代码
- 功能实现：集成到主程序
- 测试验证：生成测试代码

步骤3：验证
- 编译项目
- 运行测试
- 观察结果

完成！
```

---

### 场景2：我要把STM32项目的超声波功能移植过来

```
步骤1：在STM32项目中提取
/extract-feature 超声波避障
→ 生成：功能提取_超声波避障.md

步骤2：在MSP430项目（本项目）中迁移
/migrate-feature
【粘贴功能提取_超声波避障.md内容】

步骤3：AI自动执行7步迁移
- 硬件映射
- 代码适配
- API转换
- 集成测试

完成！
```

---

### 场景3：我想先了解开发流程

**阅读顺序：**

1. **development-workflow.md** - 了解整体流程
2. **功能迁移使用示例.md** - 看实际案例
3. 根据需求选择：
   - 从零开发 → 使用`/develop-feature`
   - 功能迁移 → 使用`/extract-feature` + `/migrate-feature`

---

## 💡 最佳实践

### ✅ 开发新功能时

1. 先检查引脚占用（README.md）
2. 使用SysConfig配置硬件
3. 遵循三层架构
4. 编写测试代码
5. 更新项目文档

### ✅ 迁移功能时

1. 完整提取源项目信息
2. 仔细检查硬件资源冲突
3. 逐步测试，不要一次改太多
4. 保留源项目的注释
5. 验证不影响现有功能

### ✅ 团队协作时

1. 统一使用这套workflow
2. 提取的功能文档可以共享
3. 遇到问题参考"常见问题"章节
4. 新功能开发完成后更新README

---

## 🔧 工具和命令

### Claude Code Skills

```bash
/extract-feature    # 提取功能
/migrate-feature    # 迁移功能
/develop-feature    # 开发功能
```

### Git命令

```bash
# 提交新功能
git add .
git commit -m "feat: 添加超声波测距功能"
git push

# 查看文档
cat development-workflow.md
```

### 项目命令

```bash
# 编译项目（在Code Composer Studio中）
Project → Build All

# 下载到MCU
Run → Debug

# 查看串口输出
mode COM3 BAUD=115200 PARITY=N DATA=8
```

---

## 📞 获取帮助

### 遇到问题？

1. **查看文档**
   - development-workflow.md - 常见问题章节
   - migration-guide.md - 故障排查章节

2. **查看项目文档**
   - README.md - 项目概览和引脚表
   - MSPM0小车功能模块封装设计.md - 架构说明

3. **询问AI**
   ```
   我在使用/develop-feature时遇到【具体问题】，如何解决？
   ```

---

## 📈 版本历史

- **v1.0** - 创建三个workflow文档
- **v1.1** - 添加三个Claude Code Skills
- **v1.2** - 添加完整使用示例

---

## 🎉 总结

现在你有了完整的workflow工具集：

- ✅ 三个Claude Code Skills (`/extract-feature`, `/migrate-feature`, `/develop-feature`)
- ✅ 四份详细的参考文档
- ✅ 实战示例和最佳实践

**开始你的第一个功能开发吧！**
