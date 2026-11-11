已修复 Sony XZ1C 的 GLES/CA shader 与 program 循环使用问题。旧实现反复提交同一 shader 的源码、重新链接同一 program 时不断追加记录，真实旧函数在第65次提交耗尽64项表。新实现更新已有记录，分开“新源码提示”和“已编译提示”，仅成功链接时替换 program/rectangle/framebuffer-fetch/sampler 缓存；失败链接保留旧桥记录。创建、使用与删除遵守 Mesa 的延后销毁语义，scalar/vector sampler 更新会失效单位缓存。

Mesa24.3.4 默认 ShaderObjects 名字按 MaxKey+1 增长。新私有 context 在尚未交给调用方且 MaxKey0 时调用 Mesa 现有 _mesa_HashEnableNameReuse；API自己持锁，非空或共享 namespace 不改。这让已销毁的名字真正回收，避免桥中名字索引仅因不断创建/删除而持续增长。内核 v724、78源、GPU allocator/mapper/SCM/PON06/RPC/VM与gl5均保持。

实机 context10 同 shader2/program3 完成160次 relink、320次绘制：rectangle/普通2D以及两个不同布局7x5/9x3纹理交替，Uniform1i/Uniform1iv改变 sampler 单位后都正确。20,480像素0差异，独立 aggregate hash193671f95edc4725；记录峰值始终1。另4次64像素正确：源码改变而未compile仍使用旧编译结果；附着shader删除后继续绘制/链接；当前program删除后继续绘制；两者真正销毁后再次创建得到相同2/3，旧rectangle/fetch记录已清。最后普通2D hash650d7be8780501fd。

失败链接的 cache_retained=1 是实机元数据证据；本轮没有把它扩展为“失败链接后继续GPU绘制已通过”。CPU ASan/UBSan验证320次relink、源码/编译提示、错误与边界回收、延后删除、同编号复用；使用真实旧函数复现第65次失败。真实初始化函数与 Mesa 启用体验证仅空私有 namespace、共享/非空跳过和不嵌套锁。generated GLI594/597/600/606/614确实指向新包装，另外1031槽保持。

| 本轮 | token | 原结果 | 自动PON06回程含健康30s | 原归档文件/字节 |
| --- | --- | --- | --- | --- |
| 6c13库CPU | 556ff45a7e8558da | PASS | 37.547s | 345 / 298740089 |
| 6c13库GPU | 7b32456ef4380479 | REVISE，立即同名门槛未过 | 38.859s | 328 / 200114049 |
| 9a598库CPU | 8d3ec9848f07081a | PASS | 37.188s | 345 / 302147515 |
| 9a598库GPU | 267a14c78145d7af | PASS | 39.657s | 336 / 201303739 |
| 9a598库面板 | 7db1ddfb37aac9eb | 数据PASS，视觉INCOMPLETE | 38.437s | 371 / 228950768 |

全部单download/boot/retries0，完整ACK/DRAIN/RESET/FINAL_DRAIN与健康30s后才下一轮，无人工。旧6c13库原REVISE不改写；partial_evidence.py独立整包/当前token/return核对其160循环20480像素和3次额外绘制分项，未把未观察到的recycle标记当通过。首SDK probe函数命名/零句柄编译失败、旧fixture路径误选等均保留，不曾因此向手机发送未编译的内核。

成功GPU image3978ce96a9f9cc7ccaa7467ab292523917929286454ba546afeeb994f10f257f/log958ca238e288982ffb862bc27c16ec7bb2bb439f366ab43d2f513940b00482a3；MAP_BOUNDARY serialized1/claimed1在ACK前。最后scatter243/243释放、241已发布映射撤销、orphan0/active0/root0/mapper1；caller id21/status0/released1/active0/outstanding0/retained0。lifecycle_evidence.py绑定原完整750x1624 GLES、普通Surface双向、caller原VM解除后GPU持有、动态35600px/3定义9更新、CA双context384px、160循环独立hash/实际名字复用及两个最终CLOSE/完整回程，原包与归档副本均PASS。

成功库9a59820c7e54b1626cacd49acb70a7d460be3c01c415a17429a2464bb5b11571/14675424B/FNVbb763317000ee0d7，raw3fef7b5c2178ba205a43eeb25d7406e766ffc857a804068f7af1d86ab4d2964c/blobf0e01501d7315c179544437fa4e0d3a731fa59268e64a6b7ab87c818fe4ef530。Kernelda6ddc44fc074eb393f135e1395798483fe2a52eb420dfecea883e0833136c9a仍为v724，旧6c13/e512/c5e166/所有失败与gl5保持，未部署v679或扩大RAM。

实拍提出了下一问题。相机严格override→AF→等2秒→MJPEG→每5帧抽1→一次rotate90，晚期120帧/24张，无still兜底。锁屏有绿色充电标志、白色导航条、相机按钮，时间/日期/壁纸仍未显示。照片是实际面板证据，不能扩展为主界面、完整色彩或FPS通过。早期帧有启动条纹和苹果logo，晚期图为research/evidence-20261111-v724-program-name-panel/cycle-01/camera/frame-0120.jpg。

面板这靴关闭边界附近才有AegirPoster继续启动，关闭标记之后创建448x239 ALPHA时钟纹理时BO分配/提交被拒，随后backboardd far18崩溃；原controller数据PASS保留，另记视觉INCOMPLETE和关闭后崩溃。此前所有像素检查通过；未把关闭后的提交拒绝误当运行中已证明的GPU硬件超时。这靴最终scatter268/268释放/264撤销、caller清零，38.437s仍完整返回。

下一需要更长的真实UI观察窗，约180s且watchdog300不改，失败仍及时正常PON06；同kernel/同库已过CPU可精确绑定复用门槛。先判断时间/日期/壁纸是否在后期正常生成，再按真实A8/半浮点/呈现链数据修复，不能用更小的离屏测试替代面板。GPU同时线程/sharegroups/其他布局planes/非零offset/声音无线/睡眠唤醒仍未完成，完整目标active。全部worker已结束，Sony独立0FCE:0DDE/OK，无in-flight。
