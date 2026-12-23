# 云轨擂台 1.2 美术说明

## 场景

本次使用内置 imagegen 生成两张独立的原创背景。输入只有下方文字。两张图均未加入界面、角色或战车，运行时由 Cocos2d-x 独立绘制前景，并按屏幕比例居中裁切背景。

### 空中机库

[Resources/hangar.png](Resources/hangar.png) 用于主车库、改装台、补给和芯片选择。

Use case: stylized-concept. Original 2D game background environment painting, panoramic landscape 2.2:1, edge to edge. A cozy industrial AIRSHIP REPAIR HANGAR floating high in luminous morning clouds for a whimsical robot vehicle building game. Clean chunky cel-shaded illustration with strong dark navy outlines, polished enamel metal, painted highlights and a touch of wear. Looking straight at the open hangar, camera level. Warm orange cranes, large gears, curved steel beams, hanging chains, tools on racks, suspended lamps, welding equipment, workbenches and hoists confined to edges FRAME the view. Huge open hangar doorway extends from 17% to 76% of width with soft light turquoise sky and cream cloudscape, distant floating turbine islands in mist. Keep left-center (x 30-48 percent, y 20-60 percent) especially calm, bright, simple, empty for placing an orange game sprite there later. Industrial floor runs perfectly horizontally in lower 34 percent, slate cobalt cast shadows and warm sun streaks. Empty space in the middle. Playful, warm, handcrafted, high-end art direction. No vehicles, no people, no creatures, no text, no lettering, no UI, no emblems, no border, no raised platform, no interface elements.

### 日落竞技场

[Resources/stadium.png](Resources/stadium.png) 用于接力赛和联赛侦察、战斗。

Use case: stylized-concept. Original ultra wide 2.2:1 panoramic 2D mobile game background illustration. Fantastic whimsical sky racing stadium built on bronze turbines floating among peach clouds at golden hour. Side-on eye level view looking out across an open air competition stadium grandstand, bleachers with distant tiny charming dot-sized cheering robot spectators, teal and orange pennants fluttering, huge ornate retrofuturistic glass observation towers on left and right edges, distant airships and curved sky bridges over deep majestic mountains. Animated adventure film quality cel-shaded painting, crisp chunky silhouettes, vivid but harmonious warm coral sun from upper left, atmospheric pink depth, soft indigo shadows, restrained chunky linework. Important: The lower central band between y=43% and 75% is deliberately quiet desaturated atmospheric blue-purple in shadow, distant details only so two brightly colored game sprites will read on top later. Keep scene perfectly level with strong horizontal composition. No foreground track or floor, no foreground props at all, no large characters, no fight, no cars, NO logos or text, no typography, signage or symbols, no interface, no borders.

## 零件和特效

[tools/art.cjs](tools/art.cjs) 中保留了 SVG 绘制代码。安装 Node.js 和 sharp 后可以用 `node tools/art.cjs` 重新导出这些 PNG。脚本不会覆盖上面的两张背景。

| 文件 | 用途 |
| --- | --- |
| chip0.png 至 chip4.png | 空插槽、电容、力场、脉冲和超频。不同图案用于区分触发条件，颜色与战斗提示相同 |
| relay.png | 双翼接力队标 |
| tool5.png、shell.png | 榴炮挂架、炮管和弹丸。弹丸由模拟器计算每个物理步的位置和速度，渲染时按速度旋转 |
| shock.png、vapor.png | 芯片激活、榴炮爆破、行驶扬尘和低耐久冒烟 |
| body30.png、body31.png | 长轴距双鳍艇的双方涂装，共用相同的船底碰撞轮廓 |
| mod4.png、mod5.png | 牵引磁环与平衡陀螺 |
| tire3.png、tire4.png | 有凸齿的攀岩轮与柔性弹簧轮 |
| rail.png | 缩场时点亮的单侧红墙，另一侧水平镜像显示 |
| tool6.png、laser.png | 棱镜发射器与激光光束。光束长度和角度由碰撞检测决定 |
| mod6.png | 反弹方块的弹簧和接触面，触发时沿车头方向伸出再回收 |
| tool7.png、mod7.png | 连续钻进的螺旋钻和近身起跳的气囊 |
| arc.png、warning.png | 缩场前的向内箭头与通电后的跳动电弧 |
