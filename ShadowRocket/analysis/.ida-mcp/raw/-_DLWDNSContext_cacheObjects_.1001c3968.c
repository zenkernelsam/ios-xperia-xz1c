// -[DLWDNSContext cacheObjects] @ 0x1001c3968
id __cdecl -[DLWDNSContext cacheObjects](DLWDNSContext *self, SEL a2)
{
  void *v3; // x20
  CFAbsoluteTime Current; // d8
  GCDLinkedMap *cacheMap; // x21
  id v6; // x20
  void *v7; // x19
  void **v9; // [xsp+0h] [xbp-60h] BYREF
  __int64 v10; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v11)(int, int, id); // [xsp+10h] [xbp-50h]
  void *v12; // [xsp+18h] [xbp-48h]
  id v13; // [xsp+20h] [xbp-40h]
  CFAbsoluteTime v14; // [xsp+28h] [xbp-38h]

  v3 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, a2);
  Current = CFAbsoluteTimeGetCurrent();
  os_unfair_lock_lock(&self->_lock);
  cacheMap = self->_cacheMap;
  v9 = _NSConcreteStackBlock;
  v10 = 3254779904LL;
  v11 = sub_1001C3A34;
  v12 = &unk_10071DB40;
  v14 = Current;
  v13 = v3;
  v6 = objc_retain(v3);
  -[GCDLinkedMap enumerateKeysAndObjectsUsingBlock:](cacheMap, "enumerateKeysAndObjectsUsingBlock:", &v9);
  os_unfair_lock_unlock(&self->_lock);
  v7 = objc_msgSend(v6, "copy", v9, v10, v11, v12);
  objc_release(v13);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v7);
}
