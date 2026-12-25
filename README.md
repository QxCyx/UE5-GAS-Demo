# UE5 GAS 战斗与技能树原型

使用 Unreal Engine 5.6、C++、蓝图和 Gameplay Ability System 制作的个人项目。玩家可以在战斧与法杖之间切换，分配有限的技能点，再通过战斗观察伤害、护盾和区域效果。

[下载实机演示 · 1 分 40 秒](Media/GAS.mp4)

![法杖范围攻击命中画面](Media/aoe.jpg)

## 演示索引

| 时间 | 可观察的行为 | 对应实现 |
| --- | --- | --- |
| 00:05 | 斧击、连段和冲刺 | 技能输入、动画蒙太奇和冷却 |
| 00:18 | 战斧换为法杖，技能栏更新 | 武器技能授予与移除 |
| 00:30 | 护盾先承伤，溢出伤害扣除生命 | 属性结算和 Gameplay Cue |
| 00:37 | 确认地面范围后施法 | Gameplay Ability 和即时 Gameplay Effect |
| 00:50 | 火球升至 3 级，追加两个属性节点，再重置 | 技能数据、升级成本和返还 |
| 01:12 | 升级和重置代码节选 | SkillTreeComponent |
| 01:27 | 从火焰走入治疗区 | 周期伤害与治疗 |

## 源码阅读顺序

1. [技能树数据](Source/GAS/GameAbilitySystem/DataTree/SkillTreeData.h) 定义节点的标签、技能类、等级上限、各级消耗和输入映射。
2. [技能树组件](Source/GAS/GameAbilitySystem/Component/SkillTreeComponent.cpp) 在 TryUpgradeSkill 中区分首次学习与后续升级，ResetAllSkills 清除已授予的能力和被动效果，按已学等级返还点数。
3. [角色基类](Source/GAS/GameAbilitySystem/Charactor/Private/BaseCharacter.cpp) 处理能力授予、移除和角色事件。
4. [基础属性集](Source/GAS/GameAbilitySystem/AttributeSet/BasicAttributeSet.cpp) 在效果执行后处理护盾和生命变化。相关标签见 [DefaultGameplayTags.ini](Config/DefaultGameplayTags.ini)。

## 验证记录

初始 10 点，火球从未学习升至 3 级时依次消耗 1、1、2 点。生命与耐力上限各升一级后余 4 点。重置时六个节点恢复至 0 级，余额恢复至 10 点。

本仓库提供项目核心 C++ 源文件、标签配置和实机视频，供阅读与评审。完整关卡、蓝图、第三方资源和引擎文件未包含，无法直接作为完整 UE 工程编译运行。
