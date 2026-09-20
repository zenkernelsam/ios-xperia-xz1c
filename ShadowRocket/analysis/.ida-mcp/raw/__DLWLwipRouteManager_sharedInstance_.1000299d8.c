// +[DLWLwipRouteManager sharedInstance] @ 0x1000299d8
id __cdecl +[DLWLwipRouteManager sharedInstance](id a1, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  block[0] = _NSConcreteStackBlock;
  block[1] = 3221225472LL;
  block[2] = sub_100029A4C;
  block[3] = &unk_100718780;
  block[4] = a1;
  if ( qword_1008013D8 != -1 )
    dispatch_once(&qword_1008013D8, block);
  return objc_retainAutoreleaseReturnValue((id)qword_1008013E0);
}
