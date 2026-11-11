已修复并实机验证 Sony XZ1C 的 CA/GLES 桥跨上下文串用状态问题。纹理单位、尺寸、ARGB swizzle、Surface复制记录/seed/存储、rectangle shader/program和framebuffer-fetch程序记录由进程全局表改为各自EAGL上下文拥有。两个不共享上下文即便复用相同GL编号，也保持自己的记录。上下文销毁释放自己的Surface引用，失败的Mesa切换保留此前上下文；共享screen的资源cache访问与引用修改加锁。v724内核、78源、GPU allocator/mapper/SCM/PON06/RPC/VM与gl5均保持。

实机使用真实生产GLI ShaderSource/Compile/Link/BindTexture/DrawArrays及Surface绑定/刷新路径，区别于此前仅检查独立copy核心的诊断。context8和9均使用texture1、program3、相同shader编号，分别为7x5 rectangle+ARGB、9x3普通2D。首次绘制、切回后不重新绑定、不变seed绘制、原Surface修改后的刷新均正确。6次8x8读回共384像素0差异，独立空间hash逐步匹配；每context只有1次存储定义与1次更新。

| 步骤 | 上下文 | 布局 | 更新次数 | GPU读回hash |
| --- | --- | --- | --- | --- |
| 0 | 8 | 7x5 rectangle/ARGB | 0 | 002733f297703395 |
| 1 | 9 | 9x3 2D | 0 | 00aa247ecc35b495 |
| 2 | 8 | 切回，不重绑 | 0 | 002733f297703395 |
| 3 | 9 | 切回，不重绑 | 0 | 00aa247ecc35b495 |
| 4 | 8 | 修改原Surface | 1 | 7fc98facff2ed4e5 |
| 5 | 9 | 修改原Surface | 1 | ee4fe7c9e2ec23b5 |

原完整750x1624三角形/纹理、普通Surface双向1218000像素、caller创建后修改/GPU写回原源/解除原VM后GPU持有继续PASS。三种动态小纹理35600px0差异、实际3定义/9更新和两个独立copy上下文检查也保持。全部原测试主体保留，并未缩小全屏测试范围。

GPU image1dd716f3254a84be06e52bc4dad381ebb45b0b188e23701b005a29c5f7361c70/token8f3838f08f462b9a/log87f86c8068f0ffe35b8b802ab15923331027e950dbd36cc404ca8c80acf342b0；606B/ssca1/download1/boot1/retries0。MAP_BOUNDARY serialized1/claimed1在ACK前，无超时旁路。ACK后/RESET前最后scatter175/175释放/175撤销/orphan0/active0/root0/mapper1；caller id24/status0/released1/active0/outstanding0/retained0。38.797s完整PON06自动回程含健康30s/ACK/DRAIN/RESET/FINAL_DRAIN。

新库CPU提前通过同Kernel准入：token0029e23491cfe78d/image2916f4e9910333249c81b8e423f0ad0771f7a6561148b1f426e8c39aa93d10c9/log15dba15df43fd1746309eb72a88dfd49e68896bf78c8d848020615cb67d9a23a；新RAM库/两次VM hash1bd31672b844f100/F12实际PASS，37.203s完整回程。两轮均无人值守，所有worker已退出，Sony独立0FCE:0DDE/OK，无in-flight。

state_evidence.py独立绑定整包、同Kernel准备/本库CPU、全部原GLES/caller/动态像素、6步独立hash、最终两个CLOSE和完整回程，对原包及归档副本均PASS。原GPU335文件/199593448B归档research/evidence-20261111-v724-ca-state-gpu，CPU348文件/283747458B归档research/evidence-20261111-v724-ca-state-cpu，逐文件SHA保持。实际JSON在research/lilac-gles-ca-state-runtime-20261111/state-actual-evidence.json。

库e512a5bca253fc44848e42d39079c462fe8a658521e0db0db3a53c0232a8a9d8/14658592B/FNV6a7402dbc62dd184；rawf46f4392ed89ad927af28207d10109fcaabe41bd29009f8daa639342fa1c73a2/blob36f196a18014e2582f09ec97a19109469de61b906d56b10ae016feec6b7e979f。Kernelda6ddc44fc074eb393f135e1395798483fe2a52eb420dfecea883e0833136c9a不改，Mac当前主源v724/78源。只新增RAM库4源改动；首版d3b3fc5a的二进制/镜像/manifest/日志与所有失败保留，未部署首版，旧v723 REVISE及c5e166/0a85258c/其它产物不覆盖。

主机ASan/UBSan检查真实CA状态/绑定/尺寸/swizzle/删除函数4000次双线程交错，以及真实screen资源cache4000次并发访问/淘汰/引用平衡；原复制/错误/VM生命周期回归保持。这些主机并发结果不等于手机同时多线程渲染已经验收。现有EAGL仍不创建sharegroups，每个GL context同一时刻仍只能在一个线程使用。shader/program名字循环复用、relink缓存失效、诊断trace全局状态还需继续处理。

真实面板UI/颜色/帧率、其它caller布局/planes/非零offset、声音无线及睡眠唤醒等完整目标仍active。摄像头用户暂不便，不催问；后续相机验收遵守override→AF→等2秒→MJPEG抽帧→rotate90。没有从175对254的总分配变化或离屏耗时推断FPS/内存收益。
