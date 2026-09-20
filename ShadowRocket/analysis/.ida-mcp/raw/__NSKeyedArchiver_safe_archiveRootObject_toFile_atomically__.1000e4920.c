// +[NSKeyedArchiver safe_archiveRootObject:toFile:atomically:] @ 0x1000e4920
// local variable allocation has failed, the output may be wrong!
bool __cdecl +[NSKeyedArchiver safe_archiveRootObject:toFile:atomically:](id a1, SEL a2, id a3, id a4, bool a5)
{
  _BOOL8 v5; // x21
  id v8; // x19
  void *v9; // x0
  void *v10; // x20
  unsigned __int8 v11; // w21

  v5 = a5;
  v8 = objc_retain(a4);
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "safe_archivedDataWithRootObject:", a3));
  v10 = v9;
  if ( v9 && objc_msgSend(v9, "length") )
    v11 = (unsigned __int8)objc_msgSend(v10, "writeToFile:atomically:", v8, v5);
  else
    v11 = 0;
  objc_release(v10);
  objc_release(v8);
  return v11;
}
