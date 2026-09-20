// -[DLWWidgetManager notifyWithBlock:] @ 0x10006a6b0
void __cdecl -[DLWWidgetManager notifyWithBlock:](DLWWidgetManager *self, SEL a2, id a3)
{
  void *v4; // x20

  v4 = objc_msgSend(a3, "copy");
  -[DLWWidgetManager setBlock:](self, "setBlock:", v4);
  objc_release(v4);
  -[DLWWidgetManager notify](self, "notify");
}
