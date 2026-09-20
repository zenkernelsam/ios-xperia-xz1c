// -[DLWRuleManager dealloc] @ 0x100086d48
void __cdecl -[DLWRuleManager dealloc](DLWRuleManager *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWRuleManager recycle](self, "recycle");
  sub_10014DF64(&self->ipv4set);
  sub_10014DF64(&self->ipv6set);
  -[DLWRuleManager setDb:](self, "setDb:", 0);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWRuleManager;
  -[DLWRuleManager dealloc](&v3, "dealloc");
}
