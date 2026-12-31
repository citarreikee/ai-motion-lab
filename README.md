# Motion Lab · AI 思考动效实验室

一个交互式 AI 思考、等待、工作状态的前端动效库。包含 87 款实验室动效（含 12 款精选粒子系列）、产品设计参考，以及独立的 Bloub 原版交互实验室。

## 运行

无需 npm 安装或模型 API。建议使用静态 HTTP 服务（ES Modules 需要通过 HTTP 加载）：

```sh
python3 -m http.server 8000
```

打开 http://localhost:8000/ 。

- 首页：搜索、分类、收藏、对比、聊天内嵌预览、播放速度、时间轴、结束状态和明暗主题。
- [产品动效研究](product-studies.html)：附出处的设计研究；闭源产品案例为独立视觉近似，并非官方实现。
- [Bloub 原版实验室](bloub.html)：14 种形状、4 种材质、6 种持续状态、10 种动作；使用原版核心引擎，配套独立交互界面。
- Bloub 的高级材质需要 WebGL 2。没有 WebGL 2 时，平面模式使用原版采样数据的 Canvas 2D 兼容渲染，其他材质显示原版静态预览图。

## 结构

- `index.html`：完整案例库与粒子精选。
- `product-studies.html`：独立产品参考研究。
- `bloub.html`、`bloub-*.js`：Bloub 实验室与首页入口。
- `vendor/bloub/`：固定版本的原版核心、原版预览素材、许可证与来源说明。

## 开源来源与署名

Bloub 由 **Jérémy Perret / MeowSora** 创作，遵循 MIT 许可。此项目采用 [上游原版核心](https://github.com/meowsora/bloub/tree/5e8392623d2da16504d67ba6eeb36038963510d0/packages/core/src)（仅移除 TypeScript 类型以便浏览器运行），未将原作者实现冒充为本项目原创。

- [上游仓库](https://github.com/meowsora/bloub)
- [完整 MIT 许可证](vendor/bloub/LICENSE.txt)
- [固定版本与来源说明](vendor/bloub/UPSTREAM.txt)

Grok 等产品的风格研究以及其他参考案例在对应页面标注原始设计资料；不代表产品官方实现或 AI 的实际内部推理过程。独立角色实验与 Bloub 原版分别展示。
