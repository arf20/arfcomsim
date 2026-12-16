/*

    arfcomsim: Socliast economic simulator
    Copyright (C) 2026 arf20 (Ángel Ruiz Fernandez)

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.

    arfcomsim.c: Entry point

*/

#include <libsecalc.h>

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>


int read_product_file(const char *fname, econ_t *e)
{
    /* pid,pname,unit_short */

    char line[256];
    size_t line_count = 0;

    FILE *file = fopen(fname, "r");
    if (!file) {
        fprintf(stderr, "error reading %s: %s\n", fname, strerror(errno));
        return -1;
    }

    while (fgets(line, 256, file)) {
        line[strlen(line) - 1] = '\0';
        char *pname = strdup(strtok(line, ","));
        char *uname = strdup(strtok(NULL, ","));

        if (!pname || !uname) {
            fprintf(stderr, "pdt:%ld: invalid line\n", line_count);
            return -1;
        }

        uint32_t uid = econ_find_unit(uname);
        if (uid == -1) {
            fprintf(stderr, "error reading product: unknown unit %s\n", uname);
            return -1;
        }

        econ_product_new(e, line_count, pname, uid);
        line_count++;
    }

    fclose(file);

    return 0;
}

int read_io_file(const char *fname, econ_t *e)
{
    /* direct_labour,{(pid$qty);(pid$qty)},output_gross,output_net,labour_content */

    char line[4096];
    size_t line_count = 0;

    FILE *file = fopen(fname, "r");
    if (!file) {
        fprintf(stderr, "error reading %s: %s\n", fname, strerror(errno));
        return -1;
    }

    while (fgets(line, 4096, file)) {
        line[strlen(line) - 1] = '\0';
        float direct_labour = atof(strtok(line, ","));
        char *inputs_str = strtok(NULL, ",");
        float output_gross = atof(strtok(NULL, ","));
        float output_net = atof(strtok(NULL, ","));
        float labour_content = atof(strtok(NULL, ","));

        if (!inputs_str) {
            fprintf(stderr, "iot:%ld: invalid line\n", line_count);
            return -1;
        }

        product_t *output_product = econ_product_get(e, line_count);

        if (!output_product) {
            fprintf(stderr, "iot:%ld: unknown product %ld\n", line_count, line_count);
            return -1;
        }

        industry_io_t *ind = econ_industry_new(e, line_count,
            strdup(output_product->name), direct_labour,
            LABOUR_WORKERS_WEEK, output_product);

        ind->output_gross.quant = output_gross;
        ind->output_net.quant = output_net;
        ind->labour_content = labour_content;

        if (*inputs_str != '{') {
            fprintf(stderr, "iot:%ld: error: '{' expected\n", line_count);
            return -1;
        }

        char *input = strtok(inputs_str + 1, ";");
        do {
            if (*input != '(') {
                fprintf(stderr, "iot:%ld: error: '(' expected\n", line_count);
                return -1;
            }
            
            char *sep = strchr(input, '$');
            if (!sep) {
                fprintf(stderr, "iot:%ld: error: '$' expected\n", line_count);
                return -1;
            }

            *sep = '\0';


            uint32_t pid = atoll(input + 1);
            if (pid == 0) {
                fprintf(stderr, "iot:%ld: error: invalid pid\n", line_count);
                return -1;
            }

            float qty = atof(sep + 1);

            product_t *p = econ_product_get(e, pid);
            if (!p) {
                fprintf(stderr, "iot:%ld: error: unknown input product\n",
                    line_count);
                return -1;
            }

            econ_industry_input_add(ind, p, qty);
        } while ((input = strtok(NULL, ";")));

        line_count++;
    }

    fclose(file);

    return 0;
}

void print_econ(const econ_t *e)
{
    printf("economy:\n  workweek: %.2f hours\n  total labour: %.2f person-weeks\n",
        e->workweek_hours, econ_labour_total(e, LABOUR_WORKERS_WEEK));
}

void print_products(const econ_t *e)
{
    printf("  products[%ld]:\n", e->products_size);
    for (int i = 0; i < e->products_size; i++)
        printf("    %d: %s in %s\n", e->products[i].id,
            e->products[i].name, e->products[i].unit->name_short);
}

void print_industries(const econ_t *e)
{
    printf("  industries[%ld]:\n", e->industries_size);
    for (int i = 0; i < e->industries_size; i++) {
        printf("    %d: %s\n", e->industries[i].id, e->industries[i].name);
        printf("      input employs %.2f workers-week\n",
            e->industries[i].labour_direct);
        for (int j = 0; j < e->industries[i].inputs_size; j++)
            printf("      input uses %s quantity %.2f %s\n",
                e->industries[i].inputs[j].product->name,
                e->industries[i].inputs[j].quant,
                e->industries[i].inputs[j].product->unit->name_short);
        printf("      output produces %s quantity %.2f gross %.2f net %s at price %.2f hours/%s\n",
            e->industries[i].output_gross.product->name,
            e->industries[i].output_gross.quant,
            e->industries[i].output_net.quant,
            e->industries[i].output_gross.product->unit->name_short,
            e->industries[i].labour_content,
            e->industries[i].output_gross.product->unit->name_short);
    }
}

void print_labour_content(const econ_t *e, unit_id_t labour_u)
{
    printf("labour contents[%ld]:\n", e->industries_size);
    for (int i = 0; i < e->industries_size; i++)
        printf("  %-16s: %.2f %s/%s\n",
            e->industries[i].output_gross.product->name,
            labour_u == LABOUR_WORK_HOURS ?
                e->workweek_hours * e->industries[i].labour_content :
                e->industries[i].labour_content,
            units[labour_u].name_long,
            e->industries[i].output_gross.product->unit->name_short);
}

void compute_labour_content(const char *pfile, const char *iofile)
{
    econ_t *econ = econ_new(35);

    if (read_product_file(pfile, econ) < 0)
        return;
    if (read_io_file(iofile, econ) < 0)
        return;

    print_econ(econ);
    print_products(econ);
    print_industries(econ);

    printf("\ncomputing labour contents...\n");
    int iter = econ_labour_content_solve2(econ, 3);
    printf("converged in %d iterations\n\n", iter);

    print_labour_content(econ, LABOUR_WORKERS_WEEK);

    econ_destroy(econ);
}


void usage(char *argv0)
{
    printf("usage: %s <command> [args...]\n\n"
           "commands:\n"
           "  compute labour-content <pdt> <iot>:     compute labour content per product unit\n",
        argv0);
}

int main(int argc, char **argv)
{
    printf("arfsecp socialist economic calculation program\n"
        "Copyright (C) 2026  Angel Ruiz Fernandez <arf20@arf20.com>\n"
        "This is free software, and you are welcome to redistribute it\n"
        "under the conditions of the GNU General Publishing License version 3;\n\n");

    if (argc < 2) {
        usage(argv[0]);
        return -1;
    } else if (argc > 2) {
        if (strcmp(argv[1], "compute") == 0) {
            if (strcmp(argv[2], "labour-content") == 0 && argc == 5) {
                compute_labour_content(argv[3], argv[4]);
            } else {
                usage(argv[0]);
                return -1;
            }
        } else {
            usage(argv[0]);
            return -1;
        }
    } else {
        usage(argv[0]);
        return -1;
    }
}

