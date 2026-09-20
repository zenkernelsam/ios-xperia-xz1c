// +[NSKeyedUnarchiver safe_unarchiveObjectWithData:] @ 0x1000e4b90
id __cdecl +[NSKeyedUnarchiver safe_unarchiveObjectWithData:](id a1, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  void *v6; // x21
  void *v7; // x20
  id v8; // x22
  id v10; // [xsp+8h] [xbp-28h] BYREF

  v4 = objc_retain(a3);
  v5 = v4;
  if ( v4 && objc_msgSend(v4, "length") )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "safe_systemObjectOfClasses"));
    v10 = 0;
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "safe_unarchivedObjectOfClasses:fromData:error:", v6, v5, &v10));
    v8 = objc_retain(v10);
    objc_release(v6);
    objc_release(v8);
  }
  else
  {
    v7 = 0;
  }
  objc_release(v5);
  return objc_autoreleaseReturnValue(v7);
}
