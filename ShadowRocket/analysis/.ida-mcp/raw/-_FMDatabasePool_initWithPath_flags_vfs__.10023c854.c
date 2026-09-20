// -[FMDatabasePool initWithPath:flags:vfs:] @ 0x10023c854
FMDatabasePool *__cdecl -[FMDatabasePool initWithPath:flags:vfs:](FMDatabasePool *self, SEL a2, id a3, int a4, id a5)
{
  id v8; // x19
  id v9; // x20
  FMDatabasePool *v10; // x22
  NSString *v11; // x0
  NSString *path; // x8
  NSString *v13; // x23
  dispatch_queue_t v14; // x0
  OS_dispatch_queue *lockQueue; // x8
  NSMutableArray *v16; // x0
  NSMutableArray *databaseInPool; // x8
  NSMutableArray *v18; // x0
  NSMutableArray *databaseOutPool; // x8
  NSString *v20; // x0
  NSString *vfsName; // x8
  objc_super v23; // [xsp+10h] [xbp-40h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a5);
  v23.receiver = self;
  v23.super_class = (Class)&OBJC_CLASS___FMDatabasePool;
  v10 = -[FMDatabasePool init](&v23, "init");
  if ( v10 )
  {
    v11 = (NSString *)objc_msgSend(v8, "copy");
    path = v10->_path;
    v10->_path = v11;
    objc_release(path);
    v13 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("fmdb.%@"), v10));
    v14 = dispatch_queue_create(-[NSString UTF8String](objc_retainAutorelease(v13), "UTF8String"), 0);
    lockQueue = v10->_lockQueue;
    v10->_lockQueue = (OS_dispatch_queue *)v14;
    objc_release(lockQueue);
    objc_release(v13);
    v16 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    databaseInPool = v10->_databaseInPool;
    v10->_databaseInPool = v16;
    objc_release(databaseInPool);
    v18 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    databaseOutPool = v10->_databaseOutPool;
    v10->_databaseOutPool = v18;
    objc_release(databaseOutPool);
    v10->_openFlags = a4;
    v20 = (NSString *)objc_msgSend(v9, "copy");
    vfsName = v10->_vfsName;
    v10->_vfsName = v20;
    objc_release(vfsName);
  }
  objc_release(v9);
  objc_release(v8);
  return v10;
}
