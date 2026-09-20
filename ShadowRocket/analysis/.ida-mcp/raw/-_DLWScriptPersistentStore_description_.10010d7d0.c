// -[DLWScriptPersistentStore description] @ 0x10010d7d0
id __cdecl -[DLWScriptPersistentStore description](DLWScriptPersistentStore *self, SEL a2)
{
  return CFSTR("$persistentStore.write(data, key)\n$persistentStore.read(key)\n$persistentStore.all()\n$persistentStore.clear()\n");
}
