// +[DLWPermissions keyOfType:] @ 0x10012bc94
id __cdecl +[DLWPermissions keyOfType:](id a1, SEL a2, signed __int64 a3)
{
  __CFString **v3; // x8

  switch ( a3 )
  {
    case 3LL:
      return objc_autoreleaseReturnValue(CFSTR("DLWPermissionTypePhotoLibrary"));
    case 2LL:
      v3 = off_10071C418;
      return objc_autoreleaseReturnValue(objc_retain(*v3));
    case 1LL:
      v3 = off_10071C410;
      return objc_autoreleaseReturnValue(objc_retain(*v3));
  }
  return objc_autoreleaseReturnValue(CFSTR("DLWPermissionTypeCamera"));
}
