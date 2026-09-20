// +[DLWProxyTunnel sharedInstance] @ 0x1000af564 size=0x74
id __cdecl +[DLWProxyTunnel sharedInstance](id a1, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  block[0] = _NSConcreteStackBlock;
  block[1] = 3221225472LL;
  block[2] = sub_1000AF5D8;
  block[3] = &unk_100718780;
  block[4] = a1;
  if ( qword_100801560 != -1 )
    dispatch_once(&qword_100801560, block);
  return objc_retainAutoreleaseReturnValue((id)qword_100801568);
}