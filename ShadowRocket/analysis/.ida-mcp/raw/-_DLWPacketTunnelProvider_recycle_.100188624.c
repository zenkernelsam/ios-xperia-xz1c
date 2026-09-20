// -[DLWPacketTunnelProvider recycle] @ 0x100188624 size=0xa4
void __cdecl -[DLWPacketTunnelProvider recycle](DLWPacketTunnelProvider *self, SEL a2)
{
  _QWORD *v2; // x19
  __int64 v3; // x1
  NSObject *v4; // x20
  _QWORD v5[5]; // [xsp+8h] [xbp-38h] BYREF

  v5[0] = _NSConcreteStackBlock;
  v5[1] = 3254779904LL;
  v5[2] = sub_1001886C8;
  v5[3] = &unk_100718448;
  v5[4] = self;
  v2 = objc_retainBlock(v5);
  if ( dispatch_get_specific(&off_10071D280) )
  {
    ((void (__fastcall *)(_QWORD *))v2[2])(v2);
  }
  else
  {
    v4 = (NSObject *)objc_retainAutoreleasedReturnValue((id)sub_100185E1C(0, v3));
    dispatch_sync(v4, v2);
    objc_release(v4);
  }
  objc_release(v2);
}