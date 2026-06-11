#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

//Pilha de float

typedef struct
{
    float dados[512];
    int topo;
} PilhaFloat;

static void pushFloat(PilhaFloat *p, float valor)
{
    p->dados[++p->topo] = valor;
}

static float popFloat(PilhaFloat *p)
{
    return p->dados[p->topo--];
}

//Pilha de strings para expressão infixa

typedef struct
{
    char expr[512][512];
    int prec[512];
    int topo;
} PilhaString;

static void pushString(PilhaString *p, const char *str, int precedencia)
{
    p->topo++;

    strcpy(p->expr[p->topo], str);
    p->prec[p->topo] = precedencia;
}

static void popString(PilhaString *p, char *str, int *precedencia)
{
    strcpy(str, p->expr[p->topo]);

    *precedencia = p->prec[p->topo];

    p->topo--;
}

//Buffer de retorno do getInFixa

static char retorno[512];

//Utilidades

static int ehOperador(const char *s)
{
    return
        strcmp(s, "+") == 0 ||
        strcmp(s, "-") == 0 ||
        strcmp(s, "*") == 0 ||
        strcmp(s, "/") == 0 ||
        strcmp(s, "%") == 0 ||
        strcmp(s, "^") == 0;
}

static int ehFuncao(const char *s)
{
    return
        strcmp(s, "raiz") == 0 ||
        strcmp(s, "sen") == 0 ||
        strcmp(s, "cos") == 0 ||
        strcmp(s, "tg") == 0 ||
        strcmp(s, "log") == 0;
}

static int ehNumero(const char *s)
{
    char *fim;

    strtof(s, &fim);

    return (*s != '\0' && *fim == '\0');
}

/* precedência */
static int prioridade(const char *op)
{
    if (strcmp(op, "+") == 0 || strcmp(op, "-") == 0)
        return 1;

    if (strcmp(op, "*") == 0 ||
        strcmp(op, "/") == 0 ||
        strcmp(op, "%") == 0)
        return 2;

    if (strcmp(op, "^") == 0)
        return 3;

    return 4;
}

static float grausParaRad(float graus)
{
    return graus * (float)M_PI / 180.0f;
}

//Avaliação de função unária

static int aplicarFuncao(const char *func, float x, float *resultado)
{
    if (strcmp(func, "raiz") == 0)
    {
        if (x < 0)
            return 0;

        *resultado = sqrtf(x);
        return 1;
    }

    if (strcmp(func, "sen") == 0)
    {
        *resultado = sinf(grausParaRad(x));
        return 1;
    }

    if (strcmp(func, "cos") == 0)
    {
        *resultado = cosf(grausParaRad(x));
        return 1;
    }

    if (strcmp(func, "tg") == 0)
    {
        *resultado = tanf(grausParaRad(x));
        return 1;
    }

    if (strcmp(func, "log") == 0)
    {
        if (x <= 0)
            return 0;

        *resultado = log10f(x);
        return 1;
    }

    return 0;
}

//Avaliação de operador binário

static int aplicarOperador(
    const char *op,
    float a,
    float b,
    float *resultado)
{
    if (strcmp(op, "+") == 0)
    {
        *resultado = a + b;
        return 1;
    }

    if (strcmp(op, "-") == 0)
    {
        *resultado = a - b;
        return 1;
    }

    if (strcmp(op, "*") == 0)
    {
        *resultado = a * b;
        return 1;
    }

    if (strcmp(op, "/") == 0)
    {
        if (b == 0)
            return 0;

        *resultado = a / b;
        return 1;
    }

    if (strcmp(op, "%") == 0)
    {
        if ((int)b == 0)
            return 0;

        *resultado = (float)((int)a % (int)b);
        return 1;
    }

    if (strcmp(op, "^") == 0)
    {
        *resultado = powf(a, b);
        return 1;
    }

    return 0;
}

//getValor

float getValor(char *Str)
{
    PilhaFloat pilha;
    pilha.topo = -1;

    char copia[512];
    strcpy(copia, Str);

    char *token = strtok(copia, " ");

    while (token != NULL)
    {
        if (ehNumero(token))
        {
            pushFloat(&pilha, (float)atof(token));
        }
        else if (ehFuncao(token))
        {
            float x;
            float r;

            if (pilha.topo < 0)
                return NAN;

            x = popFloat(&pilha);

            if (!aplicarFuncao(token, x, &r))
                return NAN;

            pushFloat(&pilha, r);
        }
        else if (ehOperador(token))
        {
            float a, b, r;

            if (pilha.topo < 1)
                return NAN;

            b = popFloat(&pilha);
            a = popFloat(&pilha);

            if (!aplicarOperador(token, a, b, &r))
                return NAN;

            pushFloat(&pilha, r);
        }
        else
        {
            return NAN;
        }

        token = strtok(NULL, " ");
    }

    if (pilha.topo != 0)
        return NAN;

    return pilha.dados[0];
}

//getInFixa

char *getInFixa(char *Str)
{
    PilhaString pilha;
    pilha.topo = -1;

    char copia[512];
    strcpy(copia, Str);

    char *token = strtok(copia, " ");

    while (token != NULL)
    {
        if (ehNumero(token))
        {
            pushString(&pilha, token, 4);
        }
        else if (ehFuncao(token))
        {
            char op[512];
            char nova[512];
            int prec;

            if (pilha.topo < 0)
                return NULL;

            popString(&pilha, op, &prec);

            sprintf(nova, "%s(%s)", token, op);

            pushString(&pilha, nova, 4);
        }
        else if (ehOperador(token))
        {
            char esq[512];
            char dir[512];
            char nova[512];

            int pEsq;
            int pDir;

            int pAtual = prioridade(token);

            if (pilha.topo < 1)
                return NULL;

            popString(&pilha, dir, &pDir);
            popString(&pilha, esq, &pEsq);

            char esqFinal[512];
            char dirFinal[512];

            strcpy(esqFinal, esq);
            strcpy(dirFinal, dir);

            /* adiciona parênteses somente quando necessário */

            if (pEsq < pAtual)
                sprintf(esqFinal, "(%s)", esq);

            if (pDir < pAtual)
                sprintf(dirFinal, "(%s)", dir);

            if ((strcmp(token, "-") == 0 ||
                 strcmp(token, "/") == 0 ||
                 strcmp(token, "%") == 0) &&
                pDir == pAtual)
            {
                sprintf(dirFinal, "(%s)", dir);
            }

            sprintf(
                nova,
                "%s%s%s",
                esqFinal,
                token,
                dirFinal);

            pushString(&pilha, nova, pAtual);
        }
        else
        {
            return NULL;
        }

        token = strtok(NULL, " ");
    }

    if (pilha.topo != 0)
        return NULL;

    strcpy(retorno, pilha.expr[0]);

    return retorno;
}
