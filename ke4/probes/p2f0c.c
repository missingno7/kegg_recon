extern int state_44d0a6;
extern int state_44d0aa;
int func_17f10(int *p);
void func_e3e8(void);
void f2f0c(void)
{
    if (state_44d0a6) {
        if (func_17f10(&state_44d0a6))
            func_e3e8();
        state_44d0aa = 0;
    }
}
