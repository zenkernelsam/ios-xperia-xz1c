// +[DLWInterfaceManager sharedInstance] @ 0x100037320
id __cdecl +[DLWInterfaceManager sharedInstance](id a1, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  block[0] = _NSConcreteStackBlock;
  block[1] = 3221225472LL;
  block[2] = sub_100037394;
  block[3] = &unk_100718780;
  block[4] = a1;
  if ( qword_1008013F8 != -1 )
    dispatch_once(&qword_1008013F8, block);
  return objc_retainAutoreleaseReturnValue((id)qword_100801400);
}
