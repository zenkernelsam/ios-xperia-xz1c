// +[NSKeyedArchiver safe_archiveRootObject:toFile:] @ 0x1000e4894
bool __cdecl +[NSKeyedArchiver safe_archiveRootObject:toFile:](id a1, SEL a2, id a3, id a4)
{
  id v6; // x19
  void *v7; // x0
  void *v8; // x20
  unsigned __int8 v9; // w21

  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "safe_archivedDataWithRootObject:", a3));
  v8 = v7;
  if ( v7 && objc_msgSend(v7, "length") )
    v9 = (unsigned __int8)objc_msgSend(v8, "writeToFile:atomically:", v6, 1);
  else
    v9 = 0;
  objc_release(v8);
  objc_release(v6);
  return v9;
}
