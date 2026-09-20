// +[DLWScriptMessageManager sharedManager] @ 0x1001acbf0
id __cdecl +[DLWScriptMessageManager sharedManager](id a1, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  block[0] = _NSConcreteStackBlock;
  block[1] = 3221225472LL;
  block[2] = sub_1001ACC64;
  block[3] = &unk_100718780;
  block[4] = a1;
  if ( qword_100801800 != -1 )
    dispatch_once(&qword_100801800, block);
  return objc_retainAutoreleaseReturnValue((id)qword_1008017F8);
}
