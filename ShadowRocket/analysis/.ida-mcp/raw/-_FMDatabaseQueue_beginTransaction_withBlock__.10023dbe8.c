// -[FMDatabaseQueue beginTransaction:withBlock:] @ 0x10023dbe8
void __cdecl -[FMDatabaseQueue beginTransaction:withBlock:](FMDatabaseQueue *self, SEL a2, signed __int64 a3, id a4)
{
  id v6; // x0
  NSObject *queue; // x21
  id v8; // x19
  _QWORD block[5]; // [xsp+8h] [xbp-58h] BYREF
  id v10; // [xsp+30h] [xbp-30h]
  signed __int64 v11; // [xsp+38h] [xbp-28h]

  v6 = objc_retain(a4);
  queue = (NSObject *)self->_queue;
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10023DC78;
  block[3] = &unk_10071CC60;
  v10 = v6;
  v11 = a3;
  block[4] = self;
  v8 = objc_retain(v6);
  dispatch_sync(queue, block);
  objc_release(v10);
  objc_release(v8);
}
