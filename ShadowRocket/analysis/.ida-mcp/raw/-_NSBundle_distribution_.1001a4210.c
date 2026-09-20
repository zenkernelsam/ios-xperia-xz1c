// -[NSBundle distribution] @ 0x1001a4210
signed __int64 __cdecl -[NSBundle distribution](NSBundle *self, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1001A4284;
  block[3] = &unk_100718448;
  block[4] = self;
  if ( qword_1008017D0 != -1 )
    dispatch_once(&qword_1008017D0, block);
  return qword_1008017C8;
}
