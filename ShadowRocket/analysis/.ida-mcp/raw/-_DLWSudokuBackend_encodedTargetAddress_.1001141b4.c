// -[DLWSudokuBackend encodedTargetAddress] @ 0x1001141b4 size=0x10c
id __cdecl -[DLWSudokuBackend encodedTargetAddress](DLWSudokuBackend *self, SEL a2)
{
  NSData *v3; // x20
  NSUInteger v4; // x21
  DLWBackendAddress *v6; // x21
  wa_address_s *v7; // x20
  __int64 var6; // x1
  void *v9; // x0
  NSData *v10; // x20
  __int128 v11; // [xsp+0h] [xbp-50h] BYREF
  __int128 v12; // [xsp+10h] [xbp-40h]
  __int64 v13; // [xsp+20h] [xbp-30h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend cachedTargetAddress](self, "cachedTargetAddress"));
  v4 = -[NSData length](v3, "length");
  objc_release(v3);
  if ( v4 )
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend cachedTargetAddress](self, "cachedTargetAddress")));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
  v7 = -[DLWBackendAddress address](v6, "address");
  objc_release(v6);
  if ( !v7 || (var6 = v7->var6) == 0 )
  {
LABEL_9:
    v9 = 0;
    return objc_autoreleaseReturnValue(v9);
  }
  v13 = 0;
  v11 = 0u;
  v12 = 0u;
  v9 = (void *)sub_1000C14E4(&v11, var6);
  if ( v9 )
  {
    sub_1000C1C14(&v11, v7);
    if ( (_QWORD)v12 == v7->var6 )
    {
      v10 = objc_retainAutoreleasedReturnValue(
              +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                &OBJC_CLASS___NSData,
                "dataWithBytesNoCopy:length:freeWhenDone:",
                v13));
      -[DLWSudokuBackend setCachedTargetAddress:](self, "setCachedTargetAddress:", v10);
      objc_release(v10);
      return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend cachedTargetAddress](self, "cachedTargetAddress")));
    }
    sub_1000C153C(&v11);
    goto LABEL_9;
  }
  return objc_autoreleaseReturnValue(v9);
}