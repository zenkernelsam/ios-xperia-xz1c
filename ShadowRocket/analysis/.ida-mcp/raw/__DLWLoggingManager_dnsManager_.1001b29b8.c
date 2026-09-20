// +[DLWLoggingManager dnsManager] @ 0x1001b29b8
id __cdecl +[DLWLoggingManager dnsManager](id a1, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  block[0] = _NSConcreteStackBlock;
  block[1] = 3221225472LL;
  block[2] = sub_1001B2A2C;
  block[3] = &unk_100718780;
  block[4] = a1;
  if ( qword_100801818 != -1 )
    dispatch_once(&qword_100801818, block);
  return objc_retainAutoreleaseReturnValue((id)qword_100801820);
}
