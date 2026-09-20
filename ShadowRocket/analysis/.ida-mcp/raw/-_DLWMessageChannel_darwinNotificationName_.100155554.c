// -[DLWMessageChannel darwinNotificationName] @ 0x100155554
id __cdecl -[DLWMessageChannel darwinNotificationName](DLWMessageChannel *self, SEL a2)
{
  NSString *v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMessageChannel listenerIdentifier](self, "listenerIdentifier"));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("com.liguangming.Shadowrocket.message."), "stringByAppendingString:", v2));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
