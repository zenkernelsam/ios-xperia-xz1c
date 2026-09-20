// -[DLWServerManager select] @ 0x100071524
void __cdecl -[DLWServerManager select](DLWServerManager *self, SEL a2)
{
  id v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  objc_msgSend(v2, "synchronize");
  objc_release(v2);
}
