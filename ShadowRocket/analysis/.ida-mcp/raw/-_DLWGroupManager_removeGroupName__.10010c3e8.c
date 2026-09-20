// -[DLWGroupManager removeGroupName:] @ 0x10010c3e8
void __cdecl -[DLWGroupManager removeGroupName:](DLWGroupManager *self, SEL a2, id a3)
{
  id v4; // x20
  NSMutableArray *v5; // x21
  id v6; // x19
  _QWORD v7[4]; // [xsp+0h] [xbp-50h] BYREF
  id v8; // [xsp+20h] [xbp-30h]
  DLWGroupManager *v9; // [xsp+28h] [xbp-28h]

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_10010C490;
  v7[3] = &unk_10071BAD0;
  v8 = v4;
  v9 = self;
  v6 = objc_retain(v4);
  -[NSMutableArray enumerateObjectsUsingBlock:](v5, "enumerateObjectsUsingBlock:", v7);
  objc_release(v5);
  objc_release(v8);
  objc_release(v6);
}
