// +[DLWPermissions setBool:forType:] @ 0x10012bdf0
// local variable allocation has failed, the output may be wrong!
void __cdecl +[DLWPermissions setBool:forType:](id a1, SEL a2, bool a3, signed __int64 a4)
{
  _BOOL8 v4; // x19
  void *v5; // x20
  id v6; // x21
  id v7; // x19

  v4 = a3;
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "keyOfType:", a4));
  v6 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  objc_msgSend(v6, "setBool:forKey:", v4, v5);
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  objc_msgSend(v7, "synchronize");
  objc_release(v7);
  objc_release(v5);
}
