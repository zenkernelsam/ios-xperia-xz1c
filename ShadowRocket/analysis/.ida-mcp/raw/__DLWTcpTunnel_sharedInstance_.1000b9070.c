// +[DLWTcpTunnel sharedInstance] @ 0x1000b9070 size=0x74
id __cdecl +[DLWTcpTunnel sharedInstance](id a1, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  block[0] = _NSConcreteStackBlock;
  block[1] = 3221225472LL;
  block[2] = sub_1000B90E4;
  block[3] = &unk_100718780;
  block[4] = a1;
  if ( qword_100801588 != -1 )
    dispatch_once(&qword_100801588, block);
  return objc_retainAutoreleaseReturnValue((id)qword_100801590);
}