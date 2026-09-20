// -[DLWServer delete] @ 0x1000634fc
void __cdecl -[DLWServer delete](DLWServer *self, SEL a2)
{
  id v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
  objc_msgSend(v3, "removeServer:", self);
  objc_release(v3);
}
