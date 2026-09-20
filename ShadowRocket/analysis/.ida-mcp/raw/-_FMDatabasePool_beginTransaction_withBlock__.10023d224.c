// -[FMDatabasePool beginTransaction:withBlock:] @ 0x10023d224
void __cdecl -[FMDatabasePool beginTransaction:withBlock:](FMDatabasePool *self, SEL a2, signed __int64 a3, id a4)
{
  void (__fastcall **v6)(id, void *, _BYTE *); // x19
  id v7; // x0
  void *v8; // x21
  char v9; // [xsp+Fh] [xbp-21h] BYREF

  v6 = (void (__fastcall **)(id, void *, _BYTE *))objc_retain(a4);
  v9 = 0;
  v7 = objc_retainAutoreleasedReturnValue(-[FMDatabasePool db](self, "db"));
  v8 = v7;
  switch ( a3 )
  {
    case 2LL:
      objc_msgSend(v7, "beginImmediateTransaction");
      break;
    case 1LL:
      objc_msgSend(v7, "beginDeferredTransaction");
      break;
    case 0LL:
      objc_msgSend(v7, "beginTransaction");
      break;
  }
  v6[2](v6, v8, &v9);
  if ( v9 == 1 )
    objc_msgSend(v8, "rollback");
  else
    objc_msgSend(v8, "commit");
  -[FMDatabasePool pushDatabaseBackInPool:](self, "pushDatabaseBackInPool:", v8);
  objc_release(v8);
  objc_release(v6);
}
