{
 "root": {
  "program": {
   "configuration": {
    "": "mst_join_order_bench_swapped.dl",
    "emit-statistics": "",
    "fact-dir": "facts",
    "include-dir": ".",
    "jobs": "1",
    "libraries": "functors",
    "library-dir": ".",
    "magic-transform": "*",
    "output-dir": ".",
    "profile": "mst-swapped.profile",
    "relationCount": "7",
    "ruleCount": "4",
    "version": "2.5",
    "warn": "all",
    "wno": "none"
   },
   "relation": {
    "Big.{bf}": {
     "maxRSS": {
      "post": 11956,
      "pre": 11956
     },
     "non-recursive-rule": {
      "Big.{bf}(x,z) :- \n   Demand(x),\n   Edge(x,z).": {
       "atom-frequency": {
        "Big.{bf}(x,z) :- \n   Demand(x),\n   Edge(x,z).": {
         "Demand": {
          "level": 0,
          "num-tuples": 0
         },
         "Edge": {
          "level": 1,
          "num-tuples": 0
         }
        }
       },
       "maxRSS": {
        "post": 11956,
        "pre": 11956
       },
       "num-tuples": 2000,
       "runtime": { "start": 22807646451, "end": 22807647251},
       "source-locator": " [1:1-1:1]"
      },
      "Big.{bf}(x,z) :- \n   Demand(x),\n   Extra(x,z).": {
       "atom-frequency": {
        "Big.{bf}(x,z) :- \n   Demand(x),\n   Extra(x,z).": {
         "Demand": {
          "level": 0,
          "num-tuples": 0
         },
         "Extra": {
          "level": 1,
          "num-tuples": 0
         }
        }
       },
       "maxRSS": {
        "post": 11956,
        "pre": 11956
       },
       "num-tuples": 0,
       "runtime": { "start": 22807647303, "end": 22807647344},
       "source-locator": " [1:1-1:1]"
      }
     },
     "num-tuples": 2000,
     "reads": 0,
     "runtime": { "start": 22807646413, "end": 22807647361},
     "source-locator": " [1:1-1:1]"
    },
    "Demand": {
     "loadtime": { "start": 22807642022, "end": 22807644105},
     "num-tuples": 2000,
     "reads": 0,
     "source-locator": "mst_join_order_bench_swapped.dl [1:7-1:13]"
    },
    "Edge": {
     "loadtime": { "start": 22807644207, "end": 22807645327},
     "num-tuples": 2000,
     "reads": 0,
     "source-locator": "mst_join_order_bench_swapped.dl [7:7-7:11]"
    },
    "Extra": {
     "loadtime": { "start": 22807645343, "end": 22807645467},
     "num-tuples": 0,
     "reads": 0,
     "source-locator": "mst_join_order_bench_swapped.dl [10:7-10:12]"
    },
    "Query": {
     "maxRSS": {
      "post": 11956,
      "pre": 11956
     },
     "non-recursive-rule": {
      "Query(z) :- \n   Demand(x),\n   R.{bf}(x,z).": {
       "atom-frequency": {
        "Query(z) :- \n   Demand(x),\n   R.{bf}(x,z).": {
         "Demand": {
          "level": 0,
          "num-tuples": 0
         },
         "R.{bf}": {
          "level": 1,
          "num-tuples": 0
         }
        }
       },
       "maxRSS": {
        "post": 11956,
        "pre": 11956
       },
       "num-tuples": 2000,
       "runtime": { "start": 22807648247, "end": 22807648516},
       "source-locator": " [1:1-1:1]"
      }
     },
     "num-tuples": 2000,
     "reads": 0,
     "runtime": { "start": 22807648210, "end": 22807648533},
     "savetime": { "start": 22807648542, "end": 22807650320},
     "source-locator": "mst_join_order_bench_swapped.dl [20:7-20:12]"
    },
    "R.{bf}": {
     "maxRSS": {
      "post": 11956,
      "pre": 11956
     },
     "non-recursive-rule": {
      "R.{bf}(x,z) :- \n   Demand(x),\n   Big.{bf}(x,z),\n   Small(z).": {
       "atom-frequency": {
        "R.{bf}(x,z) :- \n   Demand(x),\n   Big.{bf}(x,z),\n   Small(z).": {
         "Big.{bf}": {
          "level": 1,
          "num-tuples": 0
         },
         "Demand": {
          "level": 0,
          "num-tuples": 0
         }
        }
       },
       "maxRSS": {
        "post": 11956,
        "pre": 11956
       },
       "num-tuples": 2000,
       "runtime": { "start": 22807647494, "end": 22807648101},
       "source-locator": " [1:1-1:1]"
      }
     },
     "num-tuples": 2000,
     "reads": 0,
     "runtime": { "start": 22807647458, "end": 22807648119},
     "source-locator": " [1:1-1:1]"
    },
    "Small": {
     "loadtime": { "start": 22807645482, "end": 22807646114},
     "num-tuples": 2000,
     "reads": 2000,
     "source-locator": "mst_join_order_bench_swapped.dl [4:7-4:12]"
    }
   },
   "runtime": { "start": 22807641910, "end": 22807650340},
   "starttime": { "time": 22807641440},
   "statistics": {
    "relation": {
     "Big.{bf}": {
      "attributes": {
       "{0,1}": {
        "constants": {
         "{}": "1.000000"
        }
       },
       "{0}": {
        "constants": {
         "{}": "1.000000"
        }
       },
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
     "Edge": {
      "attributes": {
       "{0}": {
        "constants": {
         "{}": "1.000000"
        }
       }
      }
     },
     "Extra": {
      "attributes": {
       "{0}": {
        "constants": {
         "{}": "0.000000"
        }
       }
      }
     },
     "R.{bf}": {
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
     "22807641539": {
      "maxRSS": 11196,
      "systemtime": 30410,
      "usertime": 15205
     },
     "22807642007": {
      "maxRSS": 11196,
      "systemtime": 30939,
      "usertime": 15469
     },
     "22807642163": {
      "maxRSS": 11196,
      "systemtime": 31106,
      "usertime": 15553
     },
     "22807643247": {
      "maxRSS": 11196,
      "systemtime": 31123,
      "usertime": 15561
     },
     "22807644304": {
      "maxRSS": 11956,
      "systemtime": 32598,
      "usertime": 16299
     },
     "22807645412": {
      "maxRSS": 11956,
      "systemtime": 33374,
      "usertime": 16687
     },
     "22807645537": {
      "maxRSS": 11956,
      "systemtime": 33487,
      "usertime": 16743
     },
     "22807646470": {
      "maxRSS": 11956,
      "systemtime": 34168,
      "usertime": 17084
     },
     "22807647360": {
      "maxRSS": 11956,
      "systemtime": 34802,
      "usertime": 17401
     },
     "22807647510": {
      "maxRSS": 11956,
      "systemtime": 34908,
      "usertime": 17454
     },
     "22807648271": {
      "maxRSS": 11956,
      "systemtime": 35439,
      "usertime": 17719
     },
     "22807648596": {
      "maxRSS": 11956,
      "systemtime": 35658,
      "usertime": 17829
     },
     "22807649675": {
      "maxRSS": 11956,
      "systemtime": 35675,
      "usertime": 17837
     }
    }
   }
  }
 }
}
