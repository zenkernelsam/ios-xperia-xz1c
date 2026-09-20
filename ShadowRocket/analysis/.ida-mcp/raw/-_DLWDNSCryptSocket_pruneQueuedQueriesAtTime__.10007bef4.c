// -[DLWDNSCryptSocket pruneQueuedQueriesAtTime:] @ 0x10007bef4 size=0x10c
void __cdecl -[DLWDNSCryptSocket pruneQueuedQueriesAtTime:](DLWDNSCryptSocket *self, SEL a2, double a3)
{
  NSMutableDictionary *v5; // x20
  NSMutableDictionary *v6; // x19
  _QWORD v7[6]; // [xsp+0h] [xbp-90h] BYREF
  __int64 v8; // [xsp+30h] [xbp-60h] BYREF
  __int64 *v9; // [xsp+38h] [xbp-58h]
  __int64 v10; // [xsp+40h] [xbp-50h]
  __int64 (__fastcall *v11)(); // [xsp+48h] [xbp-48h]
  __int64 (__fastcall *v12)(); // [xsp+50h] [xbp-40h]
  id v13; // [xsp+58h] [xbp-38h]

  v8 = 0;
  v9 = &v8;
  v10 = 0x3032000000LL;
  v11 = sub_10007C018;
  v12 = sub_10007C028;
  v13 = 0;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket queuedQueries](self, "queuedQueries"));
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_10007C030;
  v7[3] = &unk_100719FC8;
  *(double *)&v7[5] = a3 + -6.0;
  v7[4] = &v8;
  -[NSMutableDictionary enumerateKeysAndObjectsUsingBlock:](v5, "enumerateKeysAndObjectsUsingBlock:", v7);
  objc_release(v5);
  if ( objc_msgSend((id)v9[5], "count") )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket queuedQueries](self, "queuedQueries"));
    -[NSMutableDictionary removeObjectsForKeys:](v6, "removeObjectsForKeys:", v9[5]);
    objc_release(v6);
  }
  _Block_object_dispose(&v8, 8);
  objc_release(v13);
}