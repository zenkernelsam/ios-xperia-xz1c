// -[NETunnelProvider isJailbroken] @ 0x100156398 size=0xdc
bool __cdecl -[NETunnelProvider isJailbroken](NETunnelProvider *self, SEL a2)
{
  NSArray *v2; // x19
  id v3; // x20
  void *v4; // x21
  NSFileManager *v5; // x22
  NSArray *v6; // x23

  v2 = objc_retainAutoreleasedReturnValue(NSSearchPathForDirectoriesInDomains(NSLibraryDirectory, 1u, 1));
  v3 = objc_retainAutoreleasedReturnValue(-[NSArray firstObject](v2, "firstObject"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "substringFromIndex:", (char *)objc_msgSend(v3, "length") - 8));
  v5 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSFileManager contentsOfDirectoryAtPath:error:](v5, "contentsOfDirectoryAtPath:error:", v4, 0));
  objc_release(v5);
  LOBYTE(v5) = -[NSArray count](v6, "count") != 0;
  objc_release(v6);
  objc_release(v4);
  objc_release(v3);
  objc_release(v2);
  return (char)v5;
}