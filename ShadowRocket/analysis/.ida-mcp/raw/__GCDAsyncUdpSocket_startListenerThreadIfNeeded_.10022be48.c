// +[GCDAsyncUdpSocket startListenerThreadIfNeeded] @ 0x10022be48 size=0x6c
void __cdecl +[GCDAsyncUdpSocket startListenerThreadIfNeeded](id a1, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  block[0] = _NSConcreteStackBlock;
  block[1] = 3221225472LL;
  block[2] = sub_10022BEB4;
  block[3] = &unk_100718780;
  block[4] = a1;
  if ( qword_100801880 != -1 )
    dispatch_once(&qword_100801880, block);
}