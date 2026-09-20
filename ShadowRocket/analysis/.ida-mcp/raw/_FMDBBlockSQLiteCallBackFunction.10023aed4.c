// _FMDBBlockSQLiteCallBackFunction @ 0x10023aed4
void __fastcall FMDBBlockSQLiteCallBackFunction(sqlite3_context *a1, __int64 a2, __int64 a3)
{
  void (__fastcall **v6)(void *, sqlite3_context *, __int64, __int64); // x19
  void *v7; // x23

  v6 = objc_retainAutoreleasedReturnValue(sqlite3_user_data(a1));
  if ( v6 )
  {
    v7 = objc_autoreleasePoolPush();
    v6[2](v6, a1, a2, a3);
    objc_autoreleasePoolPop(v7);
  }
  objc_release(v6);
}
