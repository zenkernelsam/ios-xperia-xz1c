// -[DLWServerIndexManager init] @ 0x10006aa88
DLWServerIndexManager *__cdecl -[DLWServerIndexManager init](DLWServerIndexManager *self, SEL a2)
{
  __int64 v2; // x1
  DLWServerIndexManager *v3; // x19
  __int64 v4; // x0
  NSMutableDictionary *ndic; // x8
  __int64 v6; // x1
  __int64 v7; // x0
  NSMutableDictionary *rdic; // x8
  __int64 v9; // x1
  __int64 v10; // x0
  NSMutableDictionary *sdic; // x8
  id v12; // x20
  objc_super v14; // [xsp+0h] [xbp-20h] BYREF

  v14.receiver = self;
  v14.super_class = (Class)&OBJC_CLASS___DLWServerIndexManager;
  v3 = -[DLWServerIndexManager init](&v14, "init");
  if ( v3 )
  {
    v4 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v2);
    ndic = v3->_ndic;
    v3->_ndic = (NSMutableDictionary *)v4;
    objc_release(ndic);
    v7 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v6);
    rdic = v3->_rdic;
    v3->_rdic = (NSMutableDictionary *)v7;
    objc_release(rdic);
    v10 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v9);
    sdic = v3->_sdic;
    v3->_sdic = (NSMutableDictionary *)v10;
    objc_release(sdic);
    v12 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v3->_renamesOnConflict = (unsigned __int8)objc_msgSend(
                                                v12,
                                                "boolForKey:",
                                                CFSTR("group.com.liguangming.AutoRenameSameRemarkServer"));
    objc_release(v12);
  }
  return v3;
}
