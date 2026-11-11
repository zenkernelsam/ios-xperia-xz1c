已在Sony BH905ND69G实机验证纹理存储复用与LIVE关闭边界修复。相同实际GL上下文、纹理、尺寸和格式的动态更新改用glTexSubImage2D；每种真实小纹理从4次定义变为1次定义+3次子图更新，像素仍正确。不共享GL contexts同texture编号、返回原context和再次修改也通过。

旧v723同库运行的像素组件正确，但完整回程释放失败：当前token ACK后generation172新分配首个orphan，最终allocated172/released38/unmapped38/orphaned134/active133/root1/mapper2。原controller PASS没有改写，独立composite-acceptance为REVISE_RETURN_RESOURCE_RETENTION；原335文件/210034090B保留research/evidence-20261111-v723-reuse-gpu，未重发旧候选。

真实mapper/lease/client主机A-B复现了关闭边界：已关闭LIVE后进入的新map干净拒绝；叶已经发布而最终观察前关闭LIVE会隔离新对象及原映射。新v724只在原GPU mutex下提交closing claim，与在途GPU map串行；未降低原映射/撤销校验或未知对象保留规则。2s超时保留原重启路径和原安全保留行为。原GPU文件完整前缀、allocator/mapper/SCM/PON/VM、token验证/LIVE函数/关机/final-drain主体保持；只有claim包装及新增mutex边界实现。主机真实新wrapper与两线程mapper回归ASan/UBSan通过，实际硬件验收来自以下本轮。

| 阶段 | token | 自动回程（含健康30s） | 原证据文件数/字节 |
| --- | --- | --- | --- |
| private | 81471b3f230832d3 | 37.484s | 349 / 308793272B |
| owner | 353ae85395b239cd | 37.719s | 348 / 337439186B |
| ready | cea5c168b6a09126 | 38.625s | 346 / 374426263B |
| RAM CPU | a5773817a8fbb1c4 | 38.313s | 346 / 307025685B |
| RAM GPU | 30451f179cff8894 | 38.641s | 337 / 204410300B |

五轮均download1/boot1/retries0，完整ACK/DRAIN/RESET/FINAL_DRAIN+健康30s结束后才下一轮，无人工。ready与GPU真实MAP_BOUNDARY serialized1/claimed1；CPU/owner观察模式serialized0为预期旁路。GPU token30451f179cff8894/image439403f941a284865ae2d0a3b7c833af3766b27aa1032c38e92a970563c32c1f/log656f5a399adc5ff99e5750dd9bd16f9a1e9eb6b66d60681f438791eacb54a723；606B/ssca1，38.641s完整正常PON06回程。

本轮原750×1624三角形/纹理、普通Surface双向1218000像素、caller创建后源修改→GPU/GPU写回原源/原VM解除后GPU持有、256×1/512B色表、60×60和22×27动态4次/unchanged skip均继续通过。动态三种布局每种images1/subimages3，共3次定义+9次子图更新，修改/不变绘制共35600像素0差异。独立contexts的4×64像素读回也0差异，同texture1在context6/7间切换后不会错误跳过或更新未定义存储。actual context identity/绑定/格式与尺寸进入cache key，未知owner不复用；稳定快照与最后成功seed的错误处理保持。

当前token MAP_BOUNDARY serialized1/claimed1之后、ACK之后、RESET之前：scatter allocated254/released254/unmapped254/orphaned0/active0/root0/mapper1；caller最后id20/status0/released1/active0/outstanding0/retained0，全日志无orphan或GPU timeout。此轮总体分配数量受UI工作量影响，不从总数对比推断内存或FPS提升；已验证的是减少同纹理重新定义次数、像素正确和关闭后全部测试对象释放。

boundary_evidence.py独立绑定完整镜像/同Kernel准备/当前LIVE/全部原像素/独立动态hash/ctx和实际image-subimage计数、serialized关闭marker、最后两个CLOSE与完整回程。337文件/204410300B原包逐SHA归档research/evidence-20261111-v724-boundary-gpu；actual JSON research/lilac-gles-boundary-runtime-v724/boundary-actual-evidence.json。旧失败与旧成功证据都不改。

Kernelda6ddc44fc074eb393f135e1395798483fe2a52eb420dfecea883e0833136c9a，78源；成功RAM库c5e1661076af541cbd38d0b2795fcf3e48f06b9c1cf28c4522e68919d6178cdf/14658752B/FNV2ad0d4621fa10511，rawe4d2c9ee88a3bb05cc8e60c7a3b54a599eb1330e7348406cb5b7d092e8859d64/blob430fb86311f60da82417eb3c42cf1ca8034d97ea628e4462fdddcea17a900a7f。旧v723/0a85258c及所有旧内核/库/对象/失败保留，gl5不重刷。这里只验收scatter/caller对象，GPU常驻环/固件/Surface arena另有生命周期；没有宣称所有早期E1F4可恢复。

最后Sony USB0FCE:0DDE/OK/productSO-02K、全部device/COM/camera/build worker结束，无in-flight。面板UI/颜色/实际FPS、CA其它多context/thread全局状态、其它caller布局/planes/非零offset ABI、音频与无线等完整目标active，不能mark complete；用户出门无人值守，DroidCam暂不便不催问。恢复读CONTINUE-GPU-BOUNDARY-2026-11-11.md。
