#include "io/cli_parser.h"
#include "utils/xerrori.h"
#include <unistd.h>

cli_args parse_cli_args(int argc, char *argv[])
{
    // valori di default
    cli_args args = {
        .threads = 3,
        .hash_size = 100000,
        .nmutex = 1000
    };

    int option;
    while ((option = getopt(argc, argv, "t:H:M:")) != -1)
    {
        if (option == '?')
            xtermina("Unknown option or missing argument", __LINE__, __FILE__);

        int value = xpositive_int(optarg, __LINE__, __FILE__);
        switch (option)
        {
        case 't':
            args.threads = value;
            break;
        case 'H':
            args.hash_size = value;
            break;
        case 'M':
            args.nmutex = value;
            break;
        }
    }

    if (argc - optind != 2)
        xtermina("Graph file and operations file are both required", __LINE__, __FILE__);

    args.graph_path = argv[optind];
    args.operations_path = argv[optind + 1];
    return args;
}
