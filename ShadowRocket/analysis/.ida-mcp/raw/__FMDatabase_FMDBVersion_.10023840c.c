// +[FMDatabase FMDBVersion] @ 0x10023840c
int __cdecl +[FMDatabase FMDBVersion](id a1, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  block[0] = _NSConcreteStackBlock;
  block[1] = 3221225472LL;
  block[2] = sub_100238480;
  block[3] = &unk_100718780;
  block[4] = a1;
  if ( qword_1008018A0 != -1 )
    dispatch_once(&qword_1008018A0, block);
  return dword_1008018A8;
}
