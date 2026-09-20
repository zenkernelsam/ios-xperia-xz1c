// -[FMDatabase inSavePoint:] @ 0x10023ac0c
id __cdecl -[FMDatabase inSavePoint:](FMDatabase *self, SEL a2, id a3)
{
  void (__fastcall **v4)(id, _BYTE *); // x19
  __int64 v5; // x9
  NSString *v6; // x20
  unsigned int v7; // w23
  id v8; // x22
  id v9; // x23
  id v10; // x21
  id v11; // x21
  id v13; // [xsp+10h] [xbp-50h] BYREF
  id v14; // [xsp+18h] [xbp-48h] BYREF
  id v15; // [xsp+20h] [xbp-40h] BYREF
  char v16; // [xsp+2Fh] [xbp-31h] BYREF

  v4 = (void (__fastcall **)(id, _BYTE *))objc_retain(a3);
  v5 = qword_1008018B0++;
  v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("dbSavePoint%ld"), v5));
  v16 = 0;
  v15 = 0;
  v7 = -[FMDatabase startSavePointWithName:error:](self, "startSavePointWithName:error:", v6, &v15);
  v8 = objc_retain(v15);
  if ( v7 )
  {
    if ( v4 )
    {
      v4[2](v4, &v16);
      if ( (v16 & 1) != 0 )
      {
        v14 = v8;
        -[FMDatabase rollbackToSavePointWithName:error:](self, "rollbackToSavePointWithName:error:", v6, &v14);
        v9 = objc_retain(v14);
        objc_release(v8);
        v8 = v9;
      }
    }
    v13 = v8;
    -[FMDatabase releaseSavePointWithName:error:](self, "releaseSavePointWithName:error:", v6, &v13);
    v10 = objc_retain(v13);
    objc_release(v8);
    v8 = v10;
  }
  v11 = objc_retain(v8);
  objc_release(v11);
  objc_release(v6);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v11);
}
