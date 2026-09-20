// -[DLWDohSocket setup] @ 0x1001a5618 size=0x130
void __cdecl -[DLWDohSocket setup](DLWDohSocket *self, SEL a2)
{
  llhttp__internal_s *p_parser; // x20
  __int64 v4; // x1
  void *v5; // x20
  __int64 v6; // x1
  void *v7; // x20
  __int64 v8; // x1
  void *v9; // x20
  DLWChainSocket *v10; // x20
  OS_dispatch_queue *v11; // x21
  OS_dispatch_queue *v12; // x22
  DLWChainSocket *v13; // x20

  self->flags = 15;
  p_parser = &self->parser;
  llhttp_init(&self->parser, 2, &unk_10071D700);
  p_parser->data = self;
  v5 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v4);
  -[DLWDohSocket setPendings:](self, "setPendings:", v5);
  objc_release(v5);
  v7 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v6);
  -[DLWDohSocket setQuerySet:](self, "setQuerySet:", v7);
  objc_release(v7);
  v9 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v8);
  -[DLWDohSocket setH3QuerySet:](self, "setH3QuerySet:", v9);
  objc_release(v9);
  v10 = objc_alloc(&OBJC_CLASS___DLWChainSocket);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
  v13 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
          v10,
          "initWithDelegate:delegateQueue:socketQueue:",
          self,
          v11,
          v12);
  -[DLWDobSocket setSocket:](self, "setSocket:", v13);
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
}