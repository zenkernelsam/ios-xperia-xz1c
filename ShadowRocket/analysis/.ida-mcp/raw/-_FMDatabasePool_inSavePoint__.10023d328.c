// -[FMDatabasePool inSavePoint:] @ 0x10023d328
id __cdecl -[FMDatabasePool inSavePoint:](FMDatabasePool *self, SEL a2, id a3)
{
  void (__fastcall **v4)(id, id, _BYTE *); // x19
  __int64 v5; // x9
  NSString *v6; // x21
  id v7; // x22
  unsigned int v8; // w24
  id v9; // x23
  id v10; // x24
  id v11; // x24
  id v12; // x20
  id v14; // [xsp+10h] [xbp-50h] BYREF
  id v15; // [xsp+18h] [xbp-48h] BYREF
  id v16; // [xsp+20h] [xbp-40h] BYREF
  char v17; // [xsp+2Fh] [xbp-31h] BYREF

  v4 = (void (__fastcall **)(id, id, _BYTE *))objc_retain(a3);
  v5 = qword_1008018C8++;
  v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("savePoint%ld"), v5));
  v17 = 0;
  v7 = objc_retainAutoreleasedReturnValue(-[FMDatabasePool db](self, "db"));
  v16 = 0;
  v8 = (unsigned int)objc_msgSend(v7, "startSavePointWithName:error:", v6, &v16);
  v9 = objc_retain(v16);
  if ( v8 )
  {
    v4[2](v4, v7, &v17);
    if ( v17 == 1 )
    {
      v15 = v9;
      objc_msgSend(v7, "rollbackToSavePointWithName:error:", v6, &v15);
      v10 = objc_retain(v15);
      objc_release(v9);
      v9 = v10;
    }
    v14 = v9;
    objc_msgSend(v7, "releaseSavePointWithName:error:", v6, &v14);
    v11 = objc_retain(v14);
    objc_release(v9);
    v9 = v11;
  }
  -[FMDatabasePool pushDatabaseBackInPool:](self, "pushDatabaseBackInPool:", v7);
  v12 = objc_retain(v9);
  objc_release(v12);
  objc_release(v7);
  objc_release(v6);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v12);
}
