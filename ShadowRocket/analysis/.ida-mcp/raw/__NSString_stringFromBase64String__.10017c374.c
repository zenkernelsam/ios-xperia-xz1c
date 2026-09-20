// +[NSString stringFromBase64String:] @ 0x10017c374
id __cdecl +[NSString stringFromBase64String:](id a1, SEL a2, id a3)
{
  id v3; // x19
  void *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(+[MF_Base64Codec dataFromBase64String:](&OBJC_CLASS___MF_Base64Codec, "dataFromBase64String:", a3));
  v4 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithData:encoding:", v3, 4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
