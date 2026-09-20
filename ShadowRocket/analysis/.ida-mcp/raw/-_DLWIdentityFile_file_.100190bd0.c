// -[DLWIdentityFile file] @ 0x100190bd0
id __cdecl -[DLWIdentityFile file](DLWIdentityFile *self, SEL a2)
{
  id v3; // x20
  NSString *v4; // x19
  NSString *v5; // x21
  void *v6; // x19
  void *v7; // x22

  v3 = objc_retainAutoreleasedReturnValue((id)sub_100161974(self, a2));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWCert name](self, "name"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("Keys/%@.key"), v4));
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "URLByAppendingPathComponent:", v5));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "path"));
  objc_release(v6);
  objc_release(v5);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v7);
}
