// -[DLWPacketTunnelProvider asyncReadAndProcessPackets] @ 0x10018925c size=0x74
void __cdecl -[DLWPacketTunnelProvider asyncReadAndProcessPackets](DLWPacketTunnelProvider *self, SEL a2)
{
  NSObject *v3; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  v3 = (NSObject *)objc_retainAutoreleasedReturnValue((id)sub_100185E1C(self, a2));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1001892D0;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_async(v3, block);
  objc_release(v3);
}