// -[FMDatabaseQueue initWithPath:flags:vfs:] @ 0x10023d708
// local variable allocation has failed, the output may be wrong!
FMDatabaseQueue *__cdecl -[FMDatabaseQueue initWithPath:flags:vfs:](
        FMDatabaseQueue *self,
        SEL a2,
        id a3,
        int a4,
        id a5)
{
  __int64 v6; // x22
  id v9; // x19
  id v10; // x20
  FMDatabaseQueue *v11; // x0
  FMDatabaseQueue *v12; // x21
  FMDatabase *v13; // x0
  FMDatabase *db; // x8
  NSString *v15; // x23
  dispatch_queue_t v16; // x0
  OS_dispatch_queue *queue; // x8
  NSString *v18; // x0
  NSString *vfsName; // x8
  FMDatabaseQueue *v20; // x22
  objc_super v22; // [xsp+10h] [xbp-40h] BYREF

  v6 = *(_QWORD *)&a4;
  v9 = objc_retain(a3);
  v10 = objc_retain(a5);
  v22.receiver = self;
  v22.super_class = (Class)&OBJC_CLASS___FMDatabaseQueue;
  v11 = -[FMDatabaseQueue init](&v22, "init");
  v12 = v11;
  if ( v11 )
  {
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(objc_msgSend(-[FMDatabaseQueue class](v11, "class"), "databaseClass"), "databaseWithPath:", v9));
    db = v12->_db;
    v12->_db = v13;
    objc_release(db);
    if ( !-[FMDatabase openWithFlags:vfs:](v12->_db, "openWithFlags:vfs:", v6, v10) )
    {
      NSLog(&CFSTR("Could not create database queue for path %@").isa, v9);
      v20 = 0;
      goto LABEL_6;
    }
    objc_storeStrong((id *)&v12->_path, a3);
    v15 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("fmdb.%@"), v12));
    v16 = dispatch_queue_create(-[NSString UTF8String](objc_retainAutorelease(v15), "UTF8String"), 0);
    queue = v12->_queue;
    v12->_queue = (OS_dispatch_queue *)v16;
    objc_release(queue);
    objc_release(v15);
    dispatch_queue_set_specific((dispatch_queue_t)v12->_queue, &off_10071EC30, v12, 0);
    v12->_openFlags = v6;
    v18 = (NSString *)objc_msgSend(v10, "copy");
    vfsName = v12->_vfsName;
    v12->_vfsName = v18;
    objc_release(vfsName);
  }
  v20 = objc_retain(v12);
LABEL_6:
  objc_release(v10);
  objc_release(v9);
  objc_release(v12);
  return v20;
}
