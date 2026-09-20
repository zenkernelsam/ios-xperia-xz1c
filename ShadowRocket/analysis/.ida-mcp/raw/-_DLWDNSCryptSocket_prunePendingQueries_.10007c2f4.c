// -[DLWDNSCryptSocket prunePendingQueries] @ 0x10007c2f4 size=0x170
void __cdecl -[DLWDNSCryptSocket prunePendingQueries](DLWDNSCryptSocket *self, SEL a2)
{
  double Current; // d8
  double v4; // d0
  double v5; // d0
  NSMutableDictionary *v6; // x20
  void *v7; // x21
  NSMutableDictionary *v8; // x20
  NSMutableDictionary *v9; // x19
  _QWORD v10[6]; // [xsp+0h] [xbp-90h] BYREF
  __int64 v11; // [xsp+30h] [xbp-60h] BYREF
  __int64 *v12; // [xsp+38h] [xbp-58h]
  __int64 v13; // [xsp+40h] [xbp-50h]
  __int64 (__fastcall *v14)(); // [xsp+48h] [xbp-48h]
  __int64 (__fastcall *v15)(); // [xsp+50h] [xbp-40h]
  id v16; // [xsp+58h] [xbp-38h]

  Current = CFAbsoluteTimeGetCurrent();
  -[DLWDNSCryptSocket lastPendingPruneAt](self, "lastPendingPruneAt");
  if ( Current < v4 || (-[DLWDNSCryptSocket lastPendingPruneAt](self, "lastPendingPruneAt"), Current - v5 >= 1.0) )
  {
    -[DLWDNSCryptSocket setLastPendingPruneAt:](self, "setLastPendingPruneAt:", Current);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket pendingQueries](self, "pendingQueries"));
    v7 = -[NSMutableDictionary count](v6, "count");
    objc_release(v6);
    if ( v7 )
    {
      v11 = 0;
      v12 = &v11;
      v13 = 0x3032000000LL;
      v14 = sub_10007C018;
      v15 = sub_10007C028;
      v16 = 0;
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket pendingQueries](self, "pendingQueries"));
      v10[0] = _NSConcreteStackBlock;
      v10[1] = 3254779904LL;
      v10[2] = sub_10007C47C;
      v10[3] = &unk_100719FF8;
      *(double *)&v10[5] = Current + -6.0;
      v10[4] = &v11;
      -[NSMutableDictionary enumerateKeysAndObjectsUsingBlock:](v8, "enumerateKeysAndObjectsUsingBlock:", v10);
      objc_release(v8);
      if ( objc_msgSend((id)v12[5], "count") )
      {
        v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket pendingQueries](self, "pendingQueries"));
        -[NSMutableDictionary removeObjectsForKeys:](v9, "removeObjectsForKeys:", v12[5]);
        objc_release(v9);
      }
      _Block_object_dispose(&v11, 8);
      objc_release(v16);
    }
  }
}