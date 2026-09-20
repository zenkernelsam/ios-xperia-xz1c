// -[DLWSceneManager rules] @ 0x1000a2520
id __cdecl -[DLWSceneManager rules](DLWSceneManager *self, SEL a2)
{
  void *v3; // x20
  NSMutableArray *v4; // x19
  id v5; // x20
  _QWORD v7[4]; // [xsp+8h] [xbp-38h] BYREF
  id v8; // [xsp+28h] [xbp-18h]

  v3 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, a2);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager scenes](self, "scenes"));
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_1000A25C4;
  v7[3] = &unk_100719EF8;
  v5 = objc_retain(v3);
  v8 = v5;
  -[NSMutableArray enumerateObjectsUsingBlock:](v4, "enumerateObjectsUsingBlock:", v7);
  objc_release(v4);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v5);
}
