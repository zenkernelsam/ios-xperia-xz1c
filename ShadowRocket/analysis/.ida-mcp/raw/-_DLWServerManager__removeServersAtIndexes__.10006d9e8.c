// -[DLWServerManager _removeServersAtIndexes:] @ 0x10006d9e8
void __cdecl -[DLWServerManager _removeServersAtIndexes:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x20
  NSMutableArray *v5; // x21
  NSMutableArray *v6; // x19
  _QWORD v7[5]; // [xsp+8h] [xbp-48h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_10006DAA8;
  v7[3] = &unk_100719E68;
  v7[4] = self;
  -[NSMutableArray enumerateObjectsAtIndexes:options:usingBlock:](
    v5,
    "enumerateObjectsAtIndexes:options:usingBlock:",
    v4,
    0,
    v7);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  -[NSMutableArray removeObjectsAtIndexes:](v6, "removeObjectsAtIndexes:", v4);
  objc_release(v4);
  objc_release(v6);
}
