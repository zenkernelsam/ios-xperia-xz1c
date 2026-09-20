// +[DLWScriptPersistentStore sharedInstance] @ 0x10010d020
id __cdecl +[DLWScriptPersistentStore sharedInstance](id a1, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  block[0] = _NSConcreteStackBlock;
  block[1] = 3221225472LL;
  block[2] = sub_10010D094;
  block[3] = &unk_100718780;
  block[4] = a1;
  if ( qword_100801690 != -1 )
    dispatch_once(&qword_100801690, block);
  return objc_retainAutoreleaseReturnValue((id)qword_100801698);
}
