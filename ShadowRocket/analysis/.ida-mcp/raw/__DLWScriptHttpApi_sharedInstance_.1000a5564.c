// +[DLWScriptHttpApi sharedInstance] @ 0x1000a5564
id __cdecl +[DLWScriptHttpApi sharedInstance](id a1, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  block[0] = _NSConcreteStackBlock;
  block[1] = 3221225472LL;
  block[2] = sub_1000A55D8;
  block[3] = &unk_100718780;
  block[4] = a1;
  if ( qword_100801530 != -1 )
    dispatch_once(&qword_100801530, block);
  return objc_retainAutoreleaseReturnValue((id)qword_100801538);
}
