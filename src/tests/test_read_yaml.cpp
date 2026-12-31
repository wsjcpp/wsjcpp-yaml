/*
MIT License

Copyright (c) 2019-2026 sea5kg

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

Official Source Code: https://github.com/sea5kg/sea5kg-yaml
*/

#include "helpers.h"
#include <sea5kg_yaml.h>

int main() {
  sea5kg::yaml yaml;
  std::string sFilepath = find_test_data_file("data/read-file/example-voiting-app/docker-compose.yml");
  std::string sError;
  if (!yaml.load_from_file(sFilepath, sError)) {
    std::cerr << "Error parsing: " << sError << std::endl;
    return -1;
  }

  if (yaml.get_root()->has_element("version") != true) {
    std::cerr << "has version" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("version")->is_value() != true) {
    std::cerr << "has version is value" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("version")->get_value() != "3") {
    std::cerr << "version-value" << std::endl;
    return -1;
  }

  if (yaml.get_root()->has_element("services") != true) {
    std::cerr << "has services" << std::endl;
    return -1;
  }
  if (yaml.get_root()->get_element("services")->is_map() != true) {
    std::cerr << "has services is map" << std::endl;
    return -1;
  }

  sea5kg::yaml_node *pServices = yaml.get_root()->get_element("services");

  // services.vote
  {
    if (pServices->has_element("vote") != true) {
      std::cerr << "has services.vote" << std::endl;
      return -1;
    }
    if (pServices->get_element("vote")->is_map() != true) {
      std::cerr << "services.vote is map" << std::endl;
      return -1;
    }
    if (pServices->get_element("vote")->get_keys().size() != 5) {
      std::cerr << "services.vote keys size 5" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pVote = pServices->get_element("vote");

    if (pVote->has_element("build") != true) {
      std::cerr << "has services.vote.build" << std::endl;
      return -1;
    }
    if (pVote->get_element("build")->get_value() != "./vote") {
      std::cerr << "services.vote.build val" << std::endl;
      return -1;
    }

    if (pVote->has_element("command") != true) {
      std::cerr << "has services.vote.command" << std::endl;
      return -1;
    }
    if (pVote->get_element("command")->get_value() != "python app.py") {
      std::cerr << "services.vote.command val" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pVolumes = pVote->get_element("volumes");

    if (pVolumes->is_array() != true) {
      std::cerr << "services.vote.volumes is array" << std::endl;
      return -1;
    }
    if (pVolumes->get_length() != 1) {
      std::cerr << "services.vote.volumes size 1" << std::endl;
      return -1;
    }
    if (pVolumes->get_element(0)->get_value() != "./vote:/app") {
      std::cerr << "services.vote.volumes val 0" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pVotePorts = pVote->get_element("ports");
    if (pVotePorts->is_array() != true) {
      std::cerr << "services.vote.ports is array" << std::endl;
      return -1;
    }
    if (pVotePorts->get_length() != 1) {
      std::cerr << "services.vote.ports size 1" << std::endl;
      return -1;
    }
    if (pVotePorts->get_element(0)->get_value() != "5000:80") {
      std::cerr << "services.vote.ports val 0" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pVoteNetworks = pVote->get_element("networks");
    if (pVoteNetworks->get_length() != 2) {
      std::cerr << "services.vote.networks size 2" << std::endl;
      return -1;
    }
    if (pVoteNetworks->get_element(0)->get_value() != "front-tier") {
      std::cerr << "services.vote.networks val 0" << std::endl;
      return -1;
    }
    if (pVoteNetworks->get_element(1)->get_value() != "back-tier") {
      std::cerr << "services.vote.networks val 1" << std::endl;
      return -1;
    }
  }

  // services.result
  {
    if (pServices->has_element("result") != true) {
      std::cerr << "has services.result" << std::endl;
      return -1;
    }
    if (pServices->get_element("result")->is_map() != true) {
      std::cerr << "services.result is map" << std::endl;
      return -1;
    }
    if (pServices->get_element("result")->get_keys().size() != 5) {
      std::cerr << "services.result is map" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pResult = pServices->get_element("result");

    if (pResult->has_element("build") != true) {
      std::cerr << "has services.result.build" << std::endl;
      return -1;
    }
    if (pResult->get_element("build")->get_value() != "./result") {
      std::cerr << "services.result.build val" << std::endl;
      return -1;
    }

    if (pResult->has_element("command") != true) {
      std::cerr << "has services.result.command" << std::endl;
      return -1;
    }
    if (pResult->get_element("command")->get_value() != "nodemon server.js") {
      std::cerr << "services.result.command val" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pResultVolumes = pResult->get_element("volumes");
    if (pResultVolumes->is_array() != true) {
      std::cerr << "services.result.volumes is array" << std::endl;
      return -1;
    }
    if (pResultVolumes->get_length() != 1) {
      std::cerr << "services.result.volumes size 1" << std::endl;
      return -1;
    }
    if (pResultVolumes->get_element(0)->get_value() != "./result:/app") {
      std::cerr << "services.result.volumes val 0" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pResultPorts = pResult->get_element("ports");
    if (pResultPorts->is_array() != true) {
      std::cerr << "services.result.ports is array" << std::endl;
      return -1;
    }
    if (pResultPorts->get_length() != 2) {
      std::cerr << "services.result.ports size 2" << std::endl;
      return -1;
    }
    if (pResultPorts->get_element(0)->get_value() != "5001:80") {
      std::cerr << "services.result.ports val 0" << std::endl;
      return -1;
    }
    if (pResultPorts->get_element(1)->get_value() != "5858:5858") {
      std::cerr << "services.result.ports val 1" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pResultNetworks = pResult->get_element("networks");
    if (pResultNetworks->get_length() != 2) {
      std::cerr << "services.result.networks size 2" << std::endl;
      return -1;
    }
    if (pResultNetworks->get_element(0)->get_value() != "front-tier") {
      std::cerr << "services.result.networks val 0" << std::endl;
      return -1;
    }
    if (pResultNetworks->get_element(1)->get_value() != "back-tier") {
      std::cerr << "services.result.networks val 1" << std::endl;
      return -1;
    }
  }

  // std::cerr << << std::endl; return -1;

  // services.worker
  {
    if (pServices->has_element("worker") != true) {
      std::cerr << "has services.worker" << std::endl;
      return -1;
    }
    if (pServices->get_element("worker")->is_map() != true) {
      std::cerr << "has services.worker is map" << std::endl;
      return -1;
    }
    if (pServices->get_element("worker")->get_keys().size() != 3) {
      std::cerr << "services.worker keys size 3" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pWorker = pServices->get_element("worker");

    if (pWorker->has_element("build") != true) {
      std::cerr << "has services.worker.build" << std::endl;
      return -1;
    }
    if (pWorker->has_element("depends_on") != true) {
      std::cerr << "has services.worker.depends_on" << std::endl;
      return -1;
    }
    if (pWorker->has_element("networks") != true) {
      std::cerr << "has services.worker.networks" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pWorkerBuild = pWorker->get_element("build");
    if (pWorkerBuild->is_map() != true) {
      std::cerr << "services.worker.build is map" << std::endl;
      return -1;
    }
    if (pWorkerBuild->has_element("context") != true) {
      std::cerr << "has services.worker.build.context" << std::endl;
      return -1;
    }
    if (pWorkerBuild->get_element("context")->get_value() != "./worker") {
      std::cerr << "services.worker.build.context val" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pWorkerDependsOn = pWorker->get_element("depends_on");
    if (pWorkerDependsOn->is_array() != true) {
      std::cerr << "has services.worker.depends_on" << std::endl;
      return -1;
    }
    if (pWorkerDependsOn->get_length() != 2) {
      std::cerr << "services.worker.depends_on size 2" << std::endl;
      return -1;
    }
    if (pWorkerDependsOn->get_element(0)->get_value() != "redis") {
      std::cerr << "services.worker.depends_on val 0" << std::endl;
      return -1;
    }
    if (pWorkerDependsOn->get_element(1)->get_value() != "db") {
      std::cerr << "services.worker.depends_on val 1" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pWorkerNetworks = pWorker->get_element("networks");
    if (pWorkerNetworks->get_length() != 1) {
      std::cerr << "services.worker.networks size 1" << std::endl;
      return -1;
    }
    if (pWorkerNetworks->get_element(0)->get_value() != "back-tier") {
      std::cerr << "services.worker.networks val 0" << std::endl;
      return -1;
    }
  }

  // services.redis
  {
    if (pServices->has_element("redis") != true) {
      std::cerr << "has services.redis" << std::endl;
      return -1;
    }
    if (pServices->get_element("redis")->is_map() != true) {
      std::cerr << "services.redis is map" << std::endl;
      return -1;
    }
    if (pServices->get_element("redis")->get_keys().size() != 4) {
      std::cerr << "services.redis keys size 4" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pRedis = pServices->get_element("redis");
    if (pRedis->has_element("image") != true) {
      std::cerr << "has services.redis.image" << std::endl;
      return -1;
    }
    if (pRedis->has_element("container_name") != true) {
      std::cerr << "has services.redis.container_name" << std::endl;
      return -1;
    }
    if (pRedis->has_element("ports") != true) {
      std::cerr << "has services.redis.ports" << std::endl;
      return -1;
    }
    if (pRedis->has_element("networks") != true) {
      std::cerr << "has services.redis.networks" << std::endl;
      return -1;
    }

    if (pRedis->get_element("image")->get_value() != "redis:alpine") {
      std::cerr << "services.redis.image value" << std::endl;
      return -1;
    }
    if (pRedis->get_element("container_name")->get_value() != "redis") {
      std::cerr << "services.redis.container_name" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pRedisPorts = pRedis->get_element("ports");
    // a collection in one line is an array (issue #17)
    if (pRedisPorts->is_array() != true) {
      std::cerr << "services.redis.ports is array" << std::endl;
      return -1;
    }
    if (pRedisPorts->get_length() != 1) {
      std::cerr << "services.redis.ports size 1" << std::endl;
      return -1;
    }
    if (pRedisPorts->get_element(0)->get_value() != "6379") {
      std::cerr << "services.redis.ports val 0" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pRedisNetworks = pRedis->get_element("networks");
    if (pRedisNetworks->get_length() != 1) {
      std::cerr << "services.redis.networks size 1" << std::endl;
      return -1;
    }
    if (pRedisNetworks->get_element(0)->get_value() != "back-tier") {
      std::cerr << "services.redis.networks val 0" << std::endl;
      return -1;
    }
  }

  // services.db
  {
    if (pServices->has_element("db") != true) {
      std::cerr << "has services.db" << std::endl;
      return -1;
    }
    if (pServices->get_element("db")->is_map() != true) {
      std::cerr << "has services.db is map" << std::endl;
      return -1;
    }
    if (pServices->get_element("db")->get_keys().size() != 5) {
      std::cerr << "services.db keys size 5" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pServicesDb = pServices->get_element("db");

    if (pServicesDb->has_element("image") != true) {
      std::cerr << "has services.db.image" << std::endl;
      return -1;
    }
    if (pServicesDb->get_element("image")->get_value() != "postgres:9.4") {
      std::cerr << "services.db.image value" << std::endl;
      return -1;
    }
    if (pServicesDb->get_element("container_name")->get_value() != "db") {
      std::cerr << "services.db.container_name" << std::endl;
      return -1;
    }

    if (pServicesDb->has_element("environment") != true) {
      std::cerr << "has services.db.environment" << std::endl;
      return -1;
    }
    if (pServicesDb->get_element("environment")->is_map() != true) {
      std::cerr << "services.db.environment is map" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pDbEnvironment = pServicesDb->get_element("environment");

    if (pDbEnvironment->has_element("POSTGRES_USER") != true) {
      std::cerr << "has services.db.environment.POSTGRES_USER" << std::endl;
      return -1;
    }
    if (pDbEnvironment->get_element("POSTGRES_USER")->get_value() != "postgres") {
      std::cerr << "services.db.environment.POSTGRES_USER" << std::endl;
      return -1;
    }

    if (pDbEnvironment->has_element("POSTGRES_PASSWORD") != true) {
      std::cerr << "has services.db.environment.POSTGRES_PASSWORD" << std::endl;
      return -1;
    }
    if (pDbEnvironment->get_element("POSTGRES_PASSWORD")->get_value() != "postgres") {
      std::cerr << "services.db.environment.POSTGRES_PASSWORD" << std::endl;
      return -1;
    }

    if (pServicesDb->has_element("volumes") != true) {
      std::cerr << "has services.db.volumes" << std::endl;
      return -1;
    }
    if (pServicesDb->get_element("volumes")->is_array() != true) {
      std::cerr << "services.db.volumes is array" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pDbVolumes = pServicesDb->get_element("volumes");
    if (pDbVolumes->get_length() != 1) {
      std::cerr << "services.db.volumes size 1" << std::endl;
      return -1;
    }
    if (pDbVolumes->get_element(0)->get_value() != "db-data:/var/lib/postgresql/data") {
      std::cerr << "services.db.volumes val 0" << std::endl;
      return -1;
    }

    if (pServicesDb->has_element("networks") != true) {
      std::cerr << "has services.db.networks" << std::endl;
      return -1;
    }
    if (pServicesDb->get_element("networks")->is_array() != true) {
      std::cerr << "services.db.networks is array" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pDbNetworks = pServicesDb->get_element("networks");
    if (pDbNetworks->get_length() != 1) {
      std::cerr << "services.db.networks size 1" << std::endl;
      return -1;
    }
    if (pDbNetworks->get_element(0)->get_value() != "back-tier") {
      std::cerr << "services.db.networks val 0" << std::endl;
      return -1;
    }
  }

  // volumes
  {
    if (yaml.get_root()->has_element("volumes") != true) {
      std::cerr << "has volumes" << std::endl;
      return -1;
    }
    if (yaml.get_root()->get_element("volumes")->is_map() != true) {
      std::cerr << "has volumes is map" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pVolumes = yaml.get_root()->get_element("volumes");

    if (pVolumes->has_element("db-data") != true) {
      std::cerr << "has volumes.db-data" << std::endl;
      return -1;
    }
    if (pVolumes->get_element("db-data")->is_undefined() != true) {
      std::cerr << "has volumes.db-data is undefined" << std::endl;
      return -1;
    }
    if (pVolumes->get_keys().size() != 1) {
      std::cerr << "has volumes keys size 1" << std::endl;
      return -1;
    }
  }

  // networks
  {
    if (yaml.get_root()->has_element("networks") != true) {
      std::cerr << "has networks" << std::endl;
      return -1;
    }
    if (yaml.get_root()->get_element("networks")->is_map() != true) {
      std::cerr << "has networks is map" << std::endl;
      return -1;
    }

    sea5kg::yaml_node *pNeworks = yaml.get_root()->get_element("networks");
    if (pNeworks->get_keys().size() != 2) {
      std::cerr << "has networks keys size 2" << std::endl;
      return -1;
    }

    if (pNeworks->has_element("front-tier") != true) {
      std::cerr << "has networks.front-tier" << std::endl;
      return -1;
    }
    if (pNeworks->get_element("front-tier")->is_undefined() != true) {
      std::cerr << "has networks.front-tier is undefined" << std::endl;
      return -1;
    }

    if (pNeworks->has_element("back-tier") != true) {
      std::cerr << "has networks.back-tier" << std::endl;
      return -1;
    }
    if (pNeworks->get_element("back-tier")->is_undefined() != true) {
      std::cerr << "has networks.back-tier is undefined" << std::endl;
      return -1;
    }
  }
  return 0;
}
