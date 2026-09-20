// -[DLWGroupManager useGroupName:] @ 0x10010c290
void __cdecl -[DLWGroupManager useGroupName:](DLWGroupManager *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableArray *v5; // x21
  _QWORD v6[4]; // [xsp+0h] [xbp-50h] BYREF
  id v7; // [xsp+20h] [xbp-30h]
  DLWGroupManager *v8; // [xsp+28h] [xbp-28h]

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
    v6[0] = _NSConcreteStackBlock;
    v6[1] = 3254779904LL;
    v6[2] = sub_10010C354;
    v6[3] = &unk_10071BAD0;
    v7 = objc_retain(v4);
    v8 = self;
    -[NSMutableArray enumerateObjectsUsingBlock:](v5, "enumerateObjectsUsingBlock:", v6);
    objc_release(v5);
    objc_release(v7);
  }
  else
  {
    -[DLWGroupManager setIndex:](self, "setIndex:", 0x7FFFFFFFFFFFFFFFLL);
    -[DLWGroupManager synchronize](self, "synchronize");
  }
  objc_release(v4);
}
