// +[NSData dataWithBase64String:] @ 0x10017c424
NSData *__cdecl +[NSData dataWithBase64String:](id a1, SEL a2, id a3)
{
  return (NSData *)+[MF_Base64Codec dataFromBase64String:](&OBJC_CLASS___MF_Base64Codec, "dataFromBase64String:", a3);
}
