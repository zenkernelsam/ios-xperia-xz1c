// +[DLWMuxManager sharedInstance] @ 0x10000be6c
DLWMuxManager *__cdecl +[DLWMuxManager sharedInstance](id a1, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  block[0] = _NSConcreteStackBlock;
  block[1] = 3221225472LL;
  block[2] = sub_10000BEE0;
  block[3] = &unk_100718780;
  block[4] = a1;
  if ( qword_100801370 != -1 )
    dispatch_once(&qword_100801370, block);
  return (DLWMuxManager *)objc_retainAutoreleaseReturnValue((id)qword_100801378);
}
