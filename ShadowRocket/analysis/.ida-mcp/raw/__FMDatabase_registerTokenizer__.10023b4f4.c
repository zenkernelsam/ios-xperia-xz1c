// +[FMDatabase registerTokenizer:] @ 0x10023b4f4
void __cdecl +[FMDatabase registerTokenizer:](id a1, SEL a2, id a3)
{
  objc_msgSend(a1, "registerTokenizer:withKey:", a3, CFSTR("DefaultTokenizerDelegateKey"));
}
