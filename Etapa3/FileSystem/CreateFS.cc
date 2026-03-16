#include "Storage.h"
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    FileSystem* fs = new FileSystem("drawings.img");

    if (!fs->loadStorage()) {
        std::cout << "No storage found. Creating a new one.\n";
        std::string cat = 
        "    /\\_/\\\n"
        "= ( • . • ) =\n"
        "   /      \\     \n";


        std::string moose =
        " ___            ___\n"
        "/   \\          /   \\\n"
        "\\_   \\        /  __/\n"
        " _\\   \\      /  /__\n"
        "\\___  \\____/   __/\n"
        "    \\_       _/\n"
        "      | @ @  \\_\n"
        "      |        \n"
        "    _/     /\\\n"
        "   /o)  (o/\\ \\_\n"
        "   \\_____/ /\n"
        "     \\____/\n";


        std::string spider =
        " ||  ||  \n"
        " \\\\()// \n"
        "//(__)\\\\\n"
        "||    ||\n";

        std::string owl =
        "  __________\n"
        " / ___  ___ \\\n"
        "/ / @ \\/ @ \\ \\\n"
        "\\ \\___/\\___/ /\\\n"
        " \\____\\/____/||\n"
        " /     /\\\\\\\\//\n"
        "|     |\\\\\\\\\\\\\n"
        " \\      \\\\\\\\\\\\\n"
        "   \\______/\\\\\\\\\n"
        "    _||_||_\n";

        std::string bat = 
        "  /\\\\                 /\\\\\n"
        "  / \\\\\'._   (\\\\_/)   _.'/ \\\n"
        " /_.'\'.'_\'--(\'.\')--\'_.'\'.'_\\\n"
        " | \\\\_ / `;=/ \\\" \\\\=;` \\\\ _/ |\n"
        "  \\\\/ `\\\\__|`\\\\___/`|__/`  \\\\/\n"
        "   `      \\\\(/|\\\\)/       `\n"
        "           \\\" ` \\\"\n";

        std::string aardvark =
        "       _.---._    /\\\n"
        "    ./'       \"--`\\//\n"
        "  ./              o \\\n"
        " /./\\  )______   \\__ \\\n"
        "./  / /\\ \\   | \\ \\  \\ \\\n"
        "   / /  \\ \\  | |\\ \\  \\7\n"
        "    \"     \"    \"  \"     \n";

        std::string hen = 
        "    /\"\"\\  \n"
        "   <>^  L____/|\n"
        "    `) /`   , /\n"
        "     \\ `---' /\n"
        "      `'\";\\)`\n"
        "        _/_Y\n";


        std::string cow = 
        "           __n__n__\n"
        "    .------`-\\00/-'\n"
        "   /  ##  ## (oo)\n"
        "  / \\## __   ./\n"
        "     |//YY \\|/\n"
        "     |||   |||\n";


        std::string dolphin = 
        "             ,-._\n"
        "           _.-'  '--.\n"
        "         .'      _  -`\\_\n"
        "        / .----.`_.'----'\n"
        "        ;/     `\n"
        "       /_;\n";


        std::string elephant = 
        "                         ____\n"
        "                   .---'-    \\\n"
        "      .-----------/           \\\n"
        "     /           (         ^  |   __\n"
        "&   (             \\        O  /  / .'\n"
        "'._/(              '-'  (.   (_.' /\n"
        "     \\                    \\     ./\n"
        "      |    |       |    |/ '._.'\n"
        "       )   @).____\\|  @ |\n"
        "   .  /    /       (    | \n"
        "  \\|, '_:::\\  . ..  '_:::\\ \n";


        std::string whale = 
        "       .\n"
        "      \":\"\n"
        "    ___:____     |\"\\/\"|\n"
        "  ,'        `.    \\  /\n"
        "  |  O        \\___/  |\n"
        "~^~^~^~^~^~^~^~^~^~^~^~^~\n";

        std::cout << "\nStoring Drawings\n";
        fs->storeDrawing("cat", cat);
        fs->storeDrawing("moose", moose);
        fs->storeDrawing("spider", spider);
        fs->storeDrawing("owl", owl);
        fs->storeDrawing("bat", bat);
        fs->storeDrawing("aardvark", aardvark);
        fs->storeDrawing("hen", hen);
        fs->storeDrawing("cow", cow);
        fs->storeDrawing("dolphin", dolphin);
        fs->storeDrawing("elephant", elephant);
        fs->storeDrawing("whale", whale);

        fs->createStorage();
    }

    fs->showStoredDrawings();

    return 0;
}
