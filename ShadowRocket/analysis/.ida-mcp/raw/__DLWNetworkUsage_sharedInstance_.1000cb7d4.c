// +[DLWNetworkUsage sharedInstance] @ 0x1000cb7d4
id __cdecl +[DLWNetworkUsage sharedInstance](id a1, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  block[0] = _NSConcreteStackBlock;
  block[1] = 3221225472LL;
  block[2] = sub_1000CB848;
  block[3] = &unk_100718780;
  block[4] = a1;
  if ( qword_1008015D0 != -1 )
    dispatch_once(&qword_1008015D0, block);
  return objc_retainAutoreleaseReturnValue((id)qword_1008015D8);
}
