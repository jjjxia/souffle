{
 "root": {
  "program": {
   "configuration": {
    "": "mst_join_order_bench.dl",
    "emit-statistics": "",
    "fact-dir": "facts",
    "include-dir": ".",
    "jobs": "1",
    "libraries": "functors",
    "library-dir": ".",
    "output-dir": ".",
    "profile": "no-mst.profile",
    "relationCount": "7",
    "ruleCount": "4",
    "version": "2.5",
    "warn": "all",
    "wno": "none"
   },
   "relation": {
    "Big": {
     "maxRSS": {
      "post": 11128,
      "pre": 11128
     },
     "non-recursive-rule": {
      "Big(x,z) :- \n   Edge(x,z).": {
       "atom-frequency": {
        "Big(x,z) :- \n   Edge(x,z).": {
         "Edge": {
          "level": 0,
          "num-tuples": 0
         }
        }
       },
       "maxRSS": {
        "post": 11128,
        "pre": 11128
       },
       "num-tuples": 2000,
       "runtime": { "start": 20800948159, "end": 20800948326},
       "source-locator": "mst_join_order_bench.dl [14:1-14:25]"
      },
      "Big(x,z) :- \n   Extra(x,z).": {
       "atom-frequency": {
        "Big(x,z) :- \n   Extra(x,z).": {
         "Extra": {
          "level": 0,
          "num-tuples": 0
         }
        }
       },
       "maxRSS": {
        "post": 11128,
        "pre": 11128
       },
       "num-tuples": 0,
       "runtime": { "start": 20800948342, "end": 20800948380},
       "source-locator": "mst_join_order_bench.dl [15:1-15:26]"
      }
     },
     "num-tuples": 2000,
     "reads": 0,
     "runtime": { "start": 20800948123, "end": 20800948396},
     "source-locator": "mst_join_order_bench.dl [13:7-13:10]"
    },
    "Demand": {
     "loadtime": { "start": 20800946308, "end": 20800946889},
     "num-tuples": 2000,
     "reads": 0,
     "source-locator": "mst_join_order_bench.dl [1:7-1:13]"
    },
    "Edge": {
     "loadtime": { "start": 20800946907, "end": 20800947562},
     "num-tuples": 2000,
     "reads": 0,
     "source-locator": "mst_join_order_bench.dl [7:7-7:11]"
    },
    "Extra": {
     "loadtime": { "start": 20800947577, "end": 20800947656},
     "num-tuples": 0,
     "reads": 0,
     "source-locator": "mst_join_order_bench.dl [10:7-10:12]"
    },
    "Query": {
     "maxRSS": {
      "post": 12004,
      "pre": 12004
     },
     "non-recursive-rule": {
      "Query(z) :- \n   Demand(x),\n   R(x,z).": {
       "atom-frequency": {
        "Query(z) :- \n   Demand(x),\n   R(x,z).": {
         "Demand": {
          "level": 0,
          "num-tuples": 0
         },
         "R": {
          "level": 1,
          "num-tuples": 0
         }
        }
       },
       "maxRSS": {
        "post": 12004,
        "pre": 12004
       },
       "num-tuples": 2000,
       "runtime": { "start": 20800948963, "end": 20800949235},
       "source-locator": "mst_join_order_bench.dl [21:1-21:32]"
      }
     },
     "num-tuples": 2000,
     "reads": 0,
     "runtime": { "start": 20800948927, "end": 20800949253},
     "savetime": { "start": 20800949260, "end": 20800949890},
     "source-locator": "mst_join_order_bench.dl [20:7-20:12]"
    },
    "R": {
     "maxRSS": {
      "post": 12004,
      "pre": 12004
     },
     "non-recursive-rule": {
      "R(x,z) :- \n   Small(z),\n   Big(x,z).": {
       "atom-frequency": {
        "R(x,z) :- \n   Small(z),\n   Big(x,z).": {
         "Big": {
          "level": 1,
          "num-tuples": 0
         },
         "Small": {
          "level": 0,
          "num-tuples": 0
         }
        }
       },
       "maxRSS": {
        "post": 12004,
        "pre": 12004
       },
       "num-tuples": 2000,
       "runtime": { "start": 20800948509, "end": 20800948846},
       "source-locator": "mst_join_order_bench.dl [18:1-18:32]"
      }
     },
     "num-tuples": 2000,
     "reads": 0,
     "runtime": { "start": 20800948475, "end": 20800948864},
     "source-locator": "mst_join_order_bench.dl [17:7-17:8]"
    },
    "Small": {
     "loadtime": { "start": 20800947670, "end": 20800948111},
     "num-tuples": 2000,
     "reads": 0,
     "source-locator": "mst_join_order_bench.dl [4:7-4:12]"
    }
   },
   "runtime": { "start": 20800946293, "end": 20800949919},
   "starttime": { "time": 20800946200},
   "statistics": {
    "relation": {
     "Big": {
      "attributes": {
       "{1}": {
        "constants": {
         "{}": "1.000000"
        }
       }
      }
     },
     "Demand": {
      "attributes": {
       "{0}": {
        "constants": {
         "{}": "1.000000"
        }
       }
      }
     },
     "R": {
      "attributes": {
       "{0}": {
        "constants": {
         "{}": "1.000000"
        }
       }
      }
     },
     "Small": {
      "attributes": {
       "{0}": {
        "constants": {
         "{}": "1.000000"
        }
       }
      }
     }
    }
   },
   "usage": {
    "timepoint": {
     "20800946240": {
      "maxRSS": 11128,
      "systemtime": 14798,
      "usertime": 14798
     },
     "20800946308": {
      "maxRSS": 11128,
      "systemtime": 14902,
      "usertime": 14902
     },
     "20800946966": {
      "maxRSS": 11128,
      "systemtime": 15223,
      "usertime": 15223
     },
     "20800947635": {
      "maxRSS": 11128,
      "systemtime": 15578,
      "usertime": 15578
     },
     "20800947734": {
      "maxRSS": 11128,
      "systemtime": 15640,
      "usertime": 15640
     },
     "20800948183": {
      "maxRSS": 11128,
      "systemtime": 15907,
      "usertime": 15907
     },
     "20800948398": {
      "maxRSS": 11128,
      "systemtime": 16041,
      "usertime": 16041
     },
     "20800948531": {
      "maxRSS": 12004,
      "systemtime": 16116,
      "usertime": 16116
     },
     "20800948983": {
      "maxRSS": 12004,
      "systemtime": 16360,
      "usertime": 16360
     },
     "20800949315": {
      "maxRSS": 12004,
      "systemtime": 16523,
      "usertime": 16523
     }
    }
   }
  }
 }
}
