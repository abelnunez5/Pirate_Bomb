
#include "Engine.h"
#include "Render.h"
#include "Textures.h"
#include "Map.h"
#include "Log.h"
#include "Physics.h"
#include "EntityManager.h"
#include "Checkpoint.h"
#include "Door.h"
#include "Window.h"
#include "Enemy.h"

#include <math.h>
#include <vector>

Map::Map() : Module(), mapLoaded(false)
{
    name = "map";
}

// Destructor
Map::~Map()
{}

// Called before render is available
bool Map::Awake()
{
    name = "map";
    LOG("Loading Map Parser");

    return true;
}

bool Map::Start() {
    return true;
}

bool Map::Update(float dt)
{
    bool ret = true;

    if (mapLoaded) {

        Vector2D camPos = GetCameraPositionInTiles();
        Vector2D camLimit = GetCameraLimitsInTiles(camPos);

        int startX = (int)camPos.getX();
        int startY = (int)camPos.getY();
        int endX = (int)camLimit.getX();
        int endY = (int)camLimit.getY();

        if (startX < 0) startX = 0;
        if (startY < 0) startY = 0;
        if (endX > mapData.width) endX = mapData.width;
        if (endY > mapData.height) endY = mapData.height;

        // L07 TODO 5: Prepare the loop to draw all tiles in a layer + DrawTexture()
        // iterate all tiles in a layer
        for (const auto& mapLayer : mapData.layers) {

            Properties::Property* drawProp = mapLayer->properties.GetProperty("Draw"); //

            //L09 TODO 7: Check if the property Draw exist get the value, if it's true draw the lawyer
            if (drawProp == NULL || (drawProp != NULL && drawProp->value == true)) {
                for (int i = startX; i < endX; i++) {
                    for (int j = startY; j < endY; j++) {

                        // L07 TODO 9: Complete the draw function

                        //Get the gid from tile
                        int gid = mapLayer->Get(i, j);

                        //Check if the gid is different from 0 - some tiles are empty
                        if (gid != 0) {
                            //L09: TODO 3: Obtain the tile set using GetTilesetFromTileId
                            TileSet* tileSet = GetTilesetFromTileId(gid);

                            if (tileSet != nullptr) {
                                //Get the Rect from the tileSetTexture;
                                SDL_Rect tileRect = tileSet->GetRect(gid);
                                //Get the screen coordinates from the tile coordinates
                                Vector2D mapCoord = MapToWorld(i, j);
                                //Draw the texture
                                Engine::GetInstance().render->DrawTexture(tileSet->texture, (int)mapCoord.getX(), (int)mapCoord.getY(), &tileRect);
                            }
                        }
                    }
                }
            }
        }
    }

    return ret;
}

// L09: TODO 2: Implement function to the Tileset based on a tile id
TileSet* Map::GetTilesetFromTileId(int gid) const
{
    for (auto it = mapData.tilesets.rbegin(); it != mapData.tilesets.rend(); ++it)
    {
        if (gid >= (*it)->firstGid)
        {
            return *it;
        }
    }

    return nullptr;
}

// Called before quitting
bool Map::CleanUp()
{
    LOG("Unloading map");
   
    if (pathfinding != nullptr) {
        delete pathfinding;
        pathfinding = nullptr;
    }
    // L06: TODO 2: Make sure you clean up any memory allocated from tilesets/map
    for (const auto& tileset : mapData.tilesets) {
        delete tileset;
    }
    mapData.tilesets.clear();

    // L07 TODO 2: clean up all layer data
    for (const auto& layer : mapData.layers)
    {
        delete layer;
    }
    mapData.layers.clear();

    for (const auto& collider : colliderList) {
        Engine::GetInstance().physics->DeletePhysBody(collider);
    }

    colliderList.clear();

    mapLoaded = false;
    return true;
}

// Load new map
bool Map::Load(std::string path, std::string fileName)
{
    if (mapLoaded) {
        CleanUp();
    }

    bool ret = false;

    // Assigns the name of the map file and the path
    mapFileName = fileName;
    mapPath = path;
    std::string mapPathName = mapPath + mapFileName;

    mapFileXML.reset();
    pugi::xml_parse_result result = mapFileXML.load_file(mapPathName.c_str());

    if(result == NULL)
	{
		LOG("Could not load map xml file %s. pugi error: %s", mapPathName.c_str(), result.description());
		ret = false;
    }
    else {

        // L06: TODO 3: Implement LoadMap to load the map properties
        // retrieve the paremeters of the <map> node and store the into the mapData struct
        mapData.width = mapFileXML.child("map").attribute("width").as_int();
        mapData.height = mapFileXML.child("map").attribute("height").as_int();
        mapData.tileWidth = mapFileXML.child("map").attribute("tilewidth").as_int();
        mapData.tileHeight = mapFileXML.child("map").attribute("tileheight").as_int();

        // L06: TODO 4: Implement the LoadTileSet function to load the tileset properties
       
        //Iterate the Tileset
        for(pugi::xml_node tilesetNode = mapFileXML.child("map").child("tileset"); tilesetNode!=NULL; tilesetNode = tilesetNode.next_sibling("tileset"))
		{
            //Load Tileset attributes
			TileSet* tileSet = new TileSet();
            tileSet->firstGid = tilesetNode.attribute("firstgid").as_int();
            tileSet->name = tilesetNode.attribute("name").as_string();
            tileSet->tileWidth = tilesetNode.attribute("tilewidth").as_int();
            tileSet->tileHeight = tilesetNode.attribute("tileheight").as_int();
            tileSet->spacing = tilesetNode.attribute("spacing").as_int();
            tileSet->margin = tilesetNode.attribute("margin").as_int();
            tileSet->tileCount = tilesetNode.attribute("tilecount").as_int();
            tileSet->columns = tilesetNode.attribute("columns").as_int();

			//Load the tileset image
			std::string imgName = tilesetNode.child("image").attribute("source").as_string();
            tileSet->texture = Engine::GetInstance().textures->Load((mapPath+imgName).c_str());

			mapData.tilesets.push_back(tileSet);
		}

        // L07: TODO 3: Iterate all layers in the TMX and load each of them
        for (pugi::xml_node layerNode = mapFileXML.child("map").child("layer"); layerNode != NULL; layerNode = layerNode.next_sibling("layer")) {

            // L07: TODO 4: Implement the load of a single layer 
            //Load the attributes and saved in a new MapLayer
            MapLayer* mapLayer = new MapLayer();
            mapLayer->id = layerNode.attribute("id").as_int();
            mapLayer->name = layerNode.attribute("name").as_string();
            mapLayer->width = layerNode.attribute("width").as_int();
            mapLayer->height = layerNode.attribute("height").as_int();

            //L09: TODO 6 Call Load Layer Properties
            LoadProperties(layerNode, mapLayer->properties);

            //Iterate over all the tiles and assign the values in the data array
            for (pugi::xml_node tileNode = layerNode.child("data").child("tile"); tileNode != NULL; tileNode = tileNode.next_sibling("tile")) {
                mapLayer->tiles.push_back(tileNode.attribute("gid").as_int());
            }

            //add the layer to the map
            mapData.layers.push_back(mapLayer);
        }

        // L08 TODO 3: Create colliders
        // L08 TODO 7: Assign collider type
        // Later you can create a function here to load and create the colliders from the map

        //Iterate the layer and create colliders
        for (const auto& mapLayer : mapData.layers) 
        {
            if (mapLayer->name == "Platforms") 
            {
                std::vector<std::vector<bool>> visited(mapData.height, std::vector<bool>(mapData.width, false));    // Creamos una cuadricula para ir guardando las tiles que ya hemos checkeado

                for (int i = 0; i < mapData.width; i++) {
                    for (int j = 0; j < mapData.height; j++) {

                        int gid = mapLayer->Get(i, j);
                        if (gid != 0 && !visited[j][i]) // Se comprueba si la tile ha de tener colision y si ya la hemos checkeado
                        {
                            visited[j][i] = true;
                            int currentWidth = 1;

                            for (int k = i +1 ; k < mapData.width; ++k) // Intentamos ampliar el collider hacia la dcha
                            {
                                int next_gid = mapLayer->Get(k, j);
                                if (next_gid != 0)  // Comprobamos si la siguiente tile ha de tener collider
                                {
                                    visited[j][k] = true;
                                    currentWidth++;
                                }
                                else
                                {
                                    break;
                                }
                            }

                            float colliderWidth = (float)currentWidth * mapData.tileWidth;
                            float colliderHeight = 10.0f;

                            Vector2D mapCoord = MapToWorld(i, j);

                            float centerX = mapCoord.getX() + colliderWidth / 2.0f;
                            float centerY = mapCoord.getY() + colliderHeight / 2.0f;

                            PhysBody* c1 = Engine::GetInstance().physics.get()->CreateRectangle(centerX, centerY, colliderWidth, colliderHeight, STATIC);
                            c1->ctype = ColliderType::PLATFORM;
                            colliderList.push_back(c1);
                        }
                    }
                }
            }
            else if (mapLayer->name == "BaseMap")   // Logica para crear los colliders del mapa en base a su forma 
            {
                std::vector<std::vector<bool>> visited(mapData.height, std::vector<bool>(mapData.width, false));    // Creamos una cuadricula para ir guardando las tiles que ya hemos checkeado

                for (int j = 0; j < mapData.height; ++j)
                {
                    for (int i = 0 ; i < mapData.width; ++i) 
                    {
                        int gid = mapLayer->Get(i, j);

                        if (gid != 0 && !visited[j][i]) // Se comprueba si la tile ha de tener colision y si ya la hemos checkeado para empezar a definir el collider
                        {
                            int currentWidth = 0;

                            for (int k = i; k < mapData.width; ++k) // Encontramos el ancho del collider
                            {
                                int next_gid = mapLayer->Get(k, j);

                                if (next_gid != 0 && !visited[j][k])  // Comprobamos si la siguiente tile ha de tener collider y si ya se ha checkeado
                                {
                                    currentWidth++;
                                }
                                else
                                {
                                    break;
                                }
                            }

                            int currentHeight = 1;

                            for (int l = j + 1; l < mapData.height; ++l)    // Encontramos el alto del collider
                            {
                                bool rowIsSolid = true; // Asumimos que la fila es solida

                                for (int m = i; m < i + currentWidth; ++m)  // Se comprueba la fila en base al ancho anterior
                                {
                                    int check_gid = mapLayer->Get(m, l);

                                    if (check_gid == 0 || visited[l][m])    // Comprobamos si la siguiente tile ha de tener collider y si ya se ha checkeado
                                    {
                                        rowIsSolid = false;
                                        break;
                                    }
                                }

                                if (rowIsSolid)
                                {
                                    currentHeight++;
                                }
                                else
                                {
                                    break;
                                }
                            }

                            for (int row = j; row < j + currentHeight; ++row)
                            {
                                for (int col = i; col < i + currentWidth; ++col)
                                {
                                    visited[row][col] = true;
                                }
                            }

                            float colliderWidth = (float)currentWidth * mapData.tileWidth;
                            float colliderHeight = (float)currentHeight * mapData.tileHeight;

                            Vector2D startWorldPos = MapToWorld(i, j);

                            float centerX = startWorldPos.getX() + (colliderWidth / 2.0f);
                            float centerY = startWorldPos.getY() + (colliderHeight / 2.0f);

                            PhysBody* c1 = Engine::GetInstance().physics.get()->CreateRectangle(centerX, centerY, colliderWidth, colliderHeight, STATIC);
                            c1->ctype = ColliderType::PLATFORM;
                            colliderList.push_back(c1);
                        }
                    }
                }
            }
        }

        ret = true;

        // Creación de la zona de muerte
        if (ret == true)
        {
            int mapPixelWidth = mapData.width * mapData.tileWidth;
            int mapPixelHeight = mapData.height * mapData.tileHeight;

            int sensorHeight = 50;
            int startOffset = 64;

            int centerX = mapPixelWidth / 2;
            int centerY = mapPixelHeight + startOffset + (sensorHeight / 2);

            PhysBody* deathSensor = Engine::GetInstance().physics->CreateRectangle(centerX, centerY, mapPixelWidth, sensorHeight,bodyType::STATIC);

            deathSensor->ctype = ColliderType::DEATH_ZONE;
            colliderList.push_back(deathSensor);
        }

        // L06: TODO 5: LOG all the data loaded iterate all tilesetsand LOG everything
        if (ret == true)
        {
            LOG("Successfully parsed map XML file :%s", fileName.c_str());
            LOG("width : %d height : %d", mapData.width, mapData.height);
            LOG("tile_width : %d tile_height : %d", mapData.tileWidth, mapData.tileHeight);
            LOG("Tilesets----");

            //iterate the tilesets
            for (const auto& tileset : mapData.tilesets) {
                LOG("name : %s firstgid : %d", tileset->name.c_str(), tileset->firstGid);
                LOG("tile width : %d tile height : %d", tileset->tileWidth, tileset->tileHeight);
                LOG("spacing : %d margin : %d", tileset->spacing, tileset->margin);
            }
            			
            LOG("Layers----");

            for (const auto& layer : mapData.layers) {
                LOG("id : %d name : %s", layer->id, layer->name.c_str());
				LOG("Layer width : %d Layer height : %d", layer->width, layer->height);
            }   
        }
        else {
            LOG("Error while parsing map file: %s", mapPathName.c_str());
        }
    }
    pathfinding = new Pathfinding();
    mapLoaded = ret;
    return ret;
}

// L09: TODO 6: Load a group of properties from a
// node and fill a list with it
bool Map::LoadProperties(pugi::xml_node& node, Properties& properties)
{
    bool ret = false;

    for (pugi::xml_node propertieNode = node.child("properties").child("property"); propertieNode; propertieNode = propertieNode.next_sibling("property"))
    {
        Properties::Property* p = new Properties::Property();
        p->name = propertieNode.attribute("name").as_string();
        p->value = propertieNode.attribute("value").as_bool(); // (!!) I'm assuming that all values are bool !!

        properties.propertyList.push_back(p);
    }

    return ret;
}

// L10: TODO 7: Create a method to get the map size in pixels
Vector2D Map::GetMapSizeInPixels()
{
    Vector2D sizeInPixels;
    sizeInPixels.setX((float)(mapData.width * mapData.tileWidth));
    sizeInPixels.setY((float)(mapData.height * mapData.tileHeight));
    return sizeInPixels;
}

void Map::LoadEntities(std::shared_ptr<Player>& player) {

    //Iterate the object groups
    for (pugi::xml_node objectGroupNode = mapFileXML.child("map").child("objectgroup"); objectGroupNode != NULL; objectGroupNode = objectGroupNode.next_sibling("objectgroup")) {
        //Check if the object group is "Entities"
        if (objectGroupNode.attribute("name").as_string() == std::string("Entities")) {

            //Iterate the objects
            for (pugi::xml_node objectNode = objectGroupNode.child("object"); objectNode != NULL; objectNode = objectNode.next_sibling("object")) {

                //Get the entity type and position
                std::string entityType = objectNode.attribute("type").as_string();
                float x = objectNode.attribute("x").as_float();
                float y = objectNode.attribute("y").as_float();
                std::string name = objectNode.attribute("name").as_string(); // Para leer el nombre

                bool isAlive = true; // Por defecto vivo si no existe la propiedad
                pugi::xml_node propertiesNode = objectNode.child("properties");
                if (propertiesNode) {
                    for (pugi::xml_node prop : propertiesNode.children("property")) {
                        std::string propName = prop.attribute("name").as_string();
                        if (propName == "isAlive") {
                            isAlive = prop.attribute("value").as_bool();
                        }
                    }
                }

                // Create entity based on type
                if (entityType == "Player") {
                    // Create Player entity
                    if (player == nullptr) {
                        player = std::dynamic_pointer_cast<Player>(Engine::GetInstance().entityManager->CreateEntity(EntityType::PLAYER));
                        player->position = Vector2D(x, y);
                        player->Start();
                    }
                    //If the player already exists, just set its position
                    else {
                        player->SetPosition(Vector2D(x, y));
                    }
                }
                else if (entityType == "Pickle")
                {
                    if (isAlive)
                    {
                        std::shared_ptr<Entity> pickle = Engine::GetInstance().entityManager->CreateEntity(EntityType::PICKLE);
                        pickle->position = Vector2D(x, y);

                        std::string pickleName = objectNode.attribute("name").as_string();
                        if (!pickleName.empty()) {
                            pickle->name = pickleName;
                        }

                        pickle->Awake();
                        pickle->Start();
                    }
                }
                else if (entityType == "Whale")
                {
                    if (isAlive)
                    {
                        std::shared_ptr<Entity> whale = Engine::GetInstance().entityManager->CreateEntity(EntityType::WHALE);
                        whale->position = Vector2D(x, y);

                        std::string whaleName = objectNode.attribute("name").as_string();
                        if (!whaleName.empty()) {
                            whale->name = whaleName;
                        }
                        whale->Awake();
                        whale->Start();
                    }
                }
                else if (entityType == "Checkpoint")
                {
                    std::shared_ptr<Entity> e = Engine::GetInstance().entityManager->CreateEntity(EntityType::CHECKPOINT);
                    std::shared_ptr<Checkpoint> checkpoint = std::dynamic_pointer_cast<Checkpoint>(e);

                    checkpoint->position = Vector2D(x, y);
                    checkpoint->name = name;

                    pugi::xml_node properties = objectNode.child("properties");
                    if (properties)
                    {
                        for (pugi::xml_node prop : properties.children("property"))
                        {
                            std::string propName = prop.attribute("name").as_string();
                            if (propName == "isActive")
                            {
                                bool active = prop.attribute("value").as_bool();
                                checkpoint->SetActive(active);
                            }
                        }
                    }

                    checkpoint->Awake();
                    checkpoint->Start();

                }
                else if (entityType == "Canon")    
                {
                    std::shared_ptr<Entity> canon = Engine::GetInstance().entityManager->CreateEntity(EntityType::CANON);
                    canon->position = Vector2D(x, y);

                    std::string canonName = objectNode.attribute("name").as_string();

                    if (!canonName.empty())
                    {
                        canon->name = canonName;
                    }

                    canon->Awake();
                    canon->Start();
                }
                else if (entityType == "Live")    
                {
                    std::shared_ptr<Entity> live = Engine::GetInstance().entityManager->CreateEntity(EntityType::LIVE);
                    live->position = Vector2D(x, y);

                    std::string liveName = objectNode.attribute("name").as_string();
                    if (!liveName.empty()) {
                        live->name = liveName;
                    }
                    live->Awake();
                    live->Start();

                }
                else if (entityType == "Bomb")    
                {
                    std::shared_ptr<Entity> bombItem = Engine::GetInstance().entityManager->CreateEntity(EntityType::BOMB_ITEM);
                    bombItem->position = Vector2D(x, y);

                    std::string liveName = objectNode.attribute("name").as_string();
                    if (!liveName.empty()) {
                        bombItem->name = liveName;
                    }
                    bombItem->Awake();
                    bombItem->Start();
				}
                else if (entityType == "Door")
                {
                    std::shared_ptr<Entity> e = Engine::GetInstance().entityManager->CreateEntity(EntityType::DOOR);
                    std::shared_ptr<Door> door = std::dynamic_pointer_cast<Door>(e);

                    door->position = Vector2D(x, y);
                    door->name = name;

                    pugi::xml_node properties = objectNode.child("properties");
                    if (properties)
                    {
                        for (pugi::xml_node prop : properties.children("property"))
                        {
                            std::string propName = prop.attribute("name").as_string();
                            if (propName == "isExitDoor")
                            {
                                bool isExit = prop.attribute("value").as_bool();
                                door->SetIsExit(isExit);
                            }
                        }
                    }

                    door->Awake();
                    door->Start();
                }
                else if (entityType == "Boss")
                    if (isAlive)
                    {
                        std::shared_ptr<Entity> boss = Engine::GetInstance().entityManager->CreateEntity(EntityType::BOSS);
                        boss->position = Vector2D(x, y);

                        std::string pickleName = objectNode.attribute("name").as_string();
                        if (!pickleName.empty()) {
                            boss->name = pickleName;
                        }

                        boss->Awake();
                        boss->Start();
                    }
            }
        }
    }
}

void Map::SaveEntities(std::shared_ptr<Player> player) {

    //Iterate the object groups
    for (pugi::xml_node objectGroupNode = mapFileXML.child("map").child("objectgroup"); objectGroupNode != NULL; objectGroupNode = objectGroupNode.next_sibling("objectgroup")) {

        //Check if the object group is "Entities"
        if (objectGroupNode.attribute("name").as_string() == std::string("Entities")) {

            //Iterate the objects
            for (pugi::xml_node objectNode = objectGroupNode.child("object"); objectNode != NULL; objectNode = objectNode.next_sibling("object")) {
                std::string entityType = objectNode.attribute("type").as_string();
                std::string objectName = objectNode.attribute("name").as_string();

                // Modify entity based on type
                if (entityType == "Player") {
                    // Modify the Player entity values
                    Vector2D playerPos = player->GetPosition();
                    objectNode.attribute("x").set_value(playerPos.getX());
                    objectNode.attribute("y").set_value(playerPos.getY());
                }
                else if (entityType == "Pickle" || entityType == "Whale") // Lógica para enemigos
                {
                    bool isAlive = false;
                    Vector2D currentPos;

                    for (const auto& entity : Engine::GetInstance().entityManager->entities)
                    {
                        // Comparamos por nombre y tipo para asegurar
                        if (entity->name == objectName && entity->active)
                        {
                            isAlive = true;
                            currentPos = entity->position;
                            break;
                        }
                    }

                    pugi::xml_node propertiesNode = objectNode.child("properties");
                    if (!propertiesNode) {
                        propertiesNode = objectNode.append_child("properties");
                    }

                    pugi::xml_node isAliveProp;
                    for (pugi::xml_node prop : propertiesNode.children("property")) {
                        if (std::string(prop.attribute("name").as_string()) == "isAlive") {
                            isAliveProp = prop;
                            break;
                        }
                    }
                    if (!isAliveProp) {
                        isAliveProp = propertiesNode.append_child("property");
                        isAliveProp.append_attribute("name") = "isAlive";
                        isAliveProp.append_attribute("type") = "bool";
                    }

                    isAliveProp.attribute("value").set_value(isAlive);

                    if (isAlive) {
                        // Si está vivo, actualizamos también su posición
                        objectNode.attribute("x").set_value(currentPos.getX());
                        objectNode.attribute("y").set_value(currentPos.getY());
                    }
                }
                else if (entityType == "Checkpoint")
                {                   
                    for (const auto& entity : Engine::GetInstance().entityManager->entities) // Buscamos la entidad en el EntityManager que tenga este mismo nombre
                    {
                        if (entity->type == EntityType::CHECKPOINT && entity->name == objectName)   // Si lo encontramos
                        {                            
                            std::shared_ptr<Checkpoint> cp = std::dynamic_pointer_cast<Checkpoint>(entity);
                            
                            pugi::xml_node properties = objectNode.child("properties"); // Buscamos la propiedad 'isActive' en el XML y la actualizamos
                            if (properties)
                            {
                                for (pugi::xml_node prop : properties.children("property"))
                                {
                                    if (std::string(prop.attribute("name").as_string()) == "isActive")
                                    {                                        
                                        prop.attribute("value").set_value(cp->IsActive());
                                        break;
                                    }
                                }
                            }
                            break;
                        }
                    }
                }
            }
        }
    }

    //Important: save the modifications to the XML 
    std::string mapPathName = mapPath + mapFileName;
    mapFileXML.save_file(mapPathName.c_str());
}

Vector2D Map::MapToWorld(int x, int y) const
{
    Vector2D ret;

    ret.setX((float)(x * mapData.tileWidth));
    ret.setY((float)(y * mapData.tileHeight));

    return ret;
}

Vector2D Map::WorldToMap(int x, int y) {

    Vector2D ret(0, 0);
    ret.setX((float)(x / mapData.tileWidth));
    ret.setY((float)(y / mapData.tileHeight));

    return ret;
}

bool Map::IsTileSolid(int x, int y)
{
    // 1. Convertimos coordenadas de mundo (píxeles) a coordenadas de mapa (tiles)
    Vector2D tileCoords = WorldToMap(x, y);
    int mapX = (int)tileCoords.getX();
    int mapY = (int)tileCoords.getY();

    // 2. Comprobamos que no nos salimos de los límites del mapa
    if (mapX < 0 || mapX >= mapData.width || mapY < 0 || mapY >= mapData.height) {
        return false; // Si está fuera del mapa, consideramos que no es sólido (o sí, según prefieras)
    }

    // 3. Iteramos sobre las capas para buscar "Platforms" o "BaseMap"
    for (const auto& layer : mapData.layers)
    {
        // Solo nos interesan las capas que tienen colisiones
        if (layer->name == "Platforms" || layer->name == "BaseMap")
        {
            // Obtenemos el GID de ese tile
            int gid = layer->Get(mapX, mapY);

            // Si es diferente de 0, significa que hay un tile ahí -> Es sólido
            if (gid != 0) {
                return true;
            }
        }
    }

    // Si ninguna capa tenía un tile en esa posición, es aire
    return false;
}

bool Map::IsTileWalkable(int tileX, int tileY) const
{
    // 1. Límites del mapa
    if (tileX < 0 || tileX >= mapData.width || tileY < 0 || tileY >= mapData.height) {
        return false; // Fuera del mapa no se camina
    }

    // 2. Iteramos TODAS las capas
    for (const auto& layer : mapData.layers)
    {
        // Solo miramos las capas que tienen colisiones físicas
        if (layer->name == "BaseMap" || layer->name == "Platforms")
        {
            // Obtenemos el GID
            int gid = layer->Get(tileX, tileY);

            // Si hay un bloque (gid != 0), entonces ESTÁ BLOQUEADO
            if (gid != 0) {
                return false; // No es transitable
            }
        }
    }

    // Si ninguna capa tenía un bloque ahí, es suelo/aire transitable
    return true;
}

bool Map::IsGridWalkable(int tileX, int tileY) const
{
    // 1. Comprobar límites del mapa
    if (tileX < 0 || tileX >= mapData.width || tileY < 0 || tileY >= mapData.height) {
        return false;
    }

    // 2. Iterar sobre las capas para ver si ALGUNA tiene un bloque sólido
    for (const auto& layer : mapData.layers)
    {
        // Miramos tanto las plataformas flotantes como el mapa base (paredes)
        if (layer->name == "Platforms" || layer->name == "BaseMap")
        {
            int gid = layer->Get(tileX, tileY);

            // Si el GID es distinto de 0, hay un bloque -> NO se puede caminar
            if (gid != 0) {
                return false;
            }
        }
    }

    // Si pasamos todas las capas y ninguna tenía bloque, es transitable
    return true;
}

Vector2D Map::GetMapSizeInTiles() const {
    return Vector2D((float)mapData.width, (float)mapData.height);
}

int Map::GetTileWidth() const {
    return mapData.tileWidth;
}

int Map::GetTileHeight() const {
    return mapData.tileHeight;
}

MapLayer* Map::GetNavigationLayer() {
    for (const auto& layer : mapData.layers) {
        // CAMBIO: Buscamos "Platforms" en lugar de "BaseMap" o "Navigation"
        if (layer->name == "Platforms") {
            return layer;
        }
    }
    return mapData.layers.front();
}

Vector2D Map::GetCameraPositionInTiles() const
{
    int camX = -Engine::GetInstance().render->camera.x;
    int camY = -Engine::GetInstance().render->camera.y;

    int tileX = camX / mapData.tileWidth;
    int tileY = camY / mapData.tileHeight;

    return Vector2D((float)tileX, (float)tileY);
}

Vector2D Map::GetCameraLimitsInTiles(Vector2D camPosTile) const
{
    // Obtenemos el tamaño de la ventana
    int w, h;
    Engine::GetInstance().window->GetWindowSize(w, h);
    int scale = Engine::GetInstance().window->GetScale();

    int viewW = w / scale;
    int viewH = h / scale;

    int tilesW = viewW / mapData.tileWidth;
    int tilesH = viewH / mapData.tileHeight;

    int margin = 2; // Cambiar margen si se quiere comprobar que el fustrum culling funciona

    return Vector2D(camPosTile.getX() + tilesW + margin, camPosTile.getY() + tilesH + margin);
}