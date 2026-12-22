#include "utils.h"



void drawSquare(float x, float y, float width, Color color = BLACK, bool centered = true) {
    DrawRectangleRec(Rectangle{ x - (centered * width / 2), y - (centered * width / 2), width, width }, color);
}

void DrawGridLines(float spacing, float width, float height, Color color)
{
    

    for (int x = 0; x <= width * spacing; x += spacing)
    {
        DrawLine(x, 0, x, height * spacing, color);
    }

    for (int y = 0; y <= height * spacing; y += spacing)
    {
        DrawLine(0, y, width * spacing, y, color);
    }
}

void DrawFadedText(float alpha) {

    Color fadeColor = Fade(DARKGREEN, alpha);

    const char* notifText = "Configuration Saved!";
    int fontSize = 20;

    // Top left, under the top bar and clear of the performance panel
    int drawX = 16;
    int drawY = 56;

    DrawRectangle(drawX - 8, drawY - 6, MeasureText(notifText, fontSize) + 16, fontSize + 12, Fade(BLACK, alpha));
    DrawText(notifText, drawX, drawY, fontSize, fadeColor);

}




void SavePairsToCSV(const std::unordered_set<std::pair<int, int>, pair_hash>& data, const std::string& filename)
{
    std::ofstream outFile(filename);

    if (!outFile.is_open())
    {
        std::cerr << "Error: Could not open file " << filename << " for writing." << std::endl;
        return;
    }
    outFile << "Row,Column\n";

    for (const auto& pair : data)
    {
        outFile << pair.first << "," << pair.second << "\n";
    }

    outFile.close();

    std::cout << "Successfully saved " << data.size() << " items to " << filename << std::endl;
}


std::unordered_set<std::pair<int, int>, pair_hash> LoadPairsFromCSV(const std::string& filename)
{
    std::unordered_set<std::pair<int, int>, pair_hash> loadedData;
    std::ifstream inFile(filename);

    if (!inFile.is_open())
    {
        std::cerr << "Error: Could not open file " << filename << " for reading." << std::endl;
        return loadedData;
    }

    std::string line;

    std::getline(inFile, line);

    while (std::getline(inFile, line))
    {
        std::stringstream ss(line);
        std::string xStr, yStr;
        if (std::getline(ss, xStr, ',') && std::getline(ss, yStr, ','))
        {
            try
            {
                int x = std::stoi(xStr);
                int y = std::stoi(yStr);

                loadedData.insert({ x, y });
            }
            catch (const std::exception& e)
            {
                std::cerr << "Warning: Skipping invalid line -> " << line << std::endl;
            }
        }
    }

    inFile.close();
    std::cout << "Successfully loaded " << loadedData.size() << " items from " << filename << std::endl;

    return loadedData;
}