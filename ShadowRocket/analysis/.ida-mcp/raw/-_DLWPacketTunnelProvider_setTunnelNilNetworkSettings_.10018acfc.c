// -[DLWPacketTunnelProvider setTunnelNilNetworkSettings] @ 0x10018acfc size=0x64
void __cdecl -[DLWPacketTunnelProvider setTunnelNilNetworkSettings](DLWPacketTunnelProvider *self, SEL a2)
{
  _QWORD v3[5]; // [xsp+8h] [xbp-38h] BYREF

  -[DLWPacketTunnelProvider stopAllTunnels](self, "stopAllTunnels");
  v3[0] = _NSConcreteStackBlock;
  v3[1] = 3254779904LL;
  v3[2] = sub_10018AD60;
  v3[3] = &unk_100718448;
  v3[4] = self;
  -[DLWPacketTunnelProvider updatePathWithCompletionHandler:](self, "updatePathWithCompletionHandler:", v3);
}